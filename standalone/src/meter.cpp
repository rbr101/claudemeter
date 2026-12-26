#include "meter.h"
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <time.h>

static Config cfg;
static MeterState state;
static SemaphoreHandle_t lock;
static volatile bool requested;

struct Answer {
    bool    session = false, week = false;
    float   sessionPct = 0, weekPct = 0;
    int64_t sessionReset = 0, weekReset = 0;
    int     retryAfter = 0;
    char    body[240] = "";
    size_t  bodyLen = 0;
};

static esp_err_t onHttp(esp_http_client_event_t* e) {
    Answer& a = *(Answer*)e->user_data;
    if (e->event_id == HTTP_EVENT_ON_HEADER) {
        const char *k = e->header_key, *v = e->header_value;
        const char* prefix = "anthropic-ratelimit-unified-";
        if (!strcasecmp(k, "retry-after")) a.retryAfter = atoi(v);
        else if (!strncasecmp(k, prefix, strlen(prefix))) {
            k += strlen(prefix);
            if      (!strcasecmp(k, "5h-utilization")) { a.session = true; a.sessionPct = atof(v) * 100; }
            else if (!strcasecmp(k, "7d-utilization")) { a.week = true;    a.weekPct = atof(v) * 100; }
            else if (!strcasecmp(k, "5h-reset")) a.sessionReset = atoll(v);
            else if (!strcasecmp(k, "7d-reset")) a.weekReset = atoll(v);
        }
    } else if (e->event_id == HTTP_EVENT_ON_DATA) {
        const size_t n = min<size_t>(e->data_len, sizeof(a.body) - 1 - a.bodyLen);
        memcpy(a.body + a.bodyLen, e->data, n);
        a.bodyLen += n;
        a.body[a.bodyLen] = 0;
    }
    return ESP_OK;
}

// One message of a single token; the limits come back in the headers.
// Returns the HTTP status, or 0 when there was no answer.
static int ask(Answer& a) {
    static const char body[] =
        "{\"model\":\"claude-haiku-5-5\",\"max_tokens\":1,\"thinking\":{\"type\":\"disabled\"},"
        "\"messages\":[{\"role\":\"user\",\"content\":\"hi\"}]}";
    esp_http_client_config_t c = {};
    c.url = "https://api.anthropic.com/v1/messages";
    c.method = HTTP_METHOD_POST;
    c.crt_bundle_attach = esp_crt_bundle_attach;   // verifies the server's certificate
    c.event_handler = onHttp;
    c.user_data = &a;
    c.timeout_ms = 20000;
    c.buffer_size = 4096;
    c.buffer_size_tx = 1024;
    c.disable_auto_redirect = true;                // never carry the token elsewhere
    c.user_agent = "claudemeter/" APP_VERSION;
    esp_http_client_handle_t h = esp_http_client_init(&c);
    if (!h) return 0;
    const String auth = "Bearer " + cfg.token;
    esp_http_client_set_header(h, "Authorization", auth.c_str());
    esp_http_client_set_header(h, "Content-Type", "application/json");
    esp_http_client_set_header(h, "anthropic-version", "2023-06-01");
    esp_http_client_set_header(h, "anthropic-beta", "oauth-2025-04-20");
    esp_http_client_set_post_field(h, body, sizeof(body) - 1);
    const esp_err_t err = esp_http_client_perform(h);
    const int status = err == ESP_OK ? esp_http_client_get_status_code(h) : 0;
    if (err != ESP_OK) Serial.printf("meter: %s\n", esp_err_to_name(err));
    esp_http_client_cleanup(h);
    return status;
}

template <class F> static void update(F f) {
    xSemaphoreTake(lock, portMAX_DELAY);
    f(state);
    xSemaphoreGive(lock);
}

MeterState meterState() {
    xSemaphoreTake(lock, portMAX_DELAY);
    MeterState s = state;
    xSemaphoreGive(lock);
    return s;
}

void meterRequest() { requested = true; }

static void task(void*) {
    int failures = 0;
    int64_t notBefore = 0;
    bool refused = false;      // a refused token stays refused: only retry when asked

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.ssid.c_str(), cfg.password.c_str());
    configTzTime(TIMEZONE, "pool.ntp.org", "time.cloudflare.com");

    for (;; vTaskDelay(pdMS_TO_TICKS(250))) {
        const bool online = WiFi.status() == WL_CONNECTED;
        const int64_t now = time(nullptr);
        const bool clock = now > 1700000000;       // also needed to check certificates
        update([&](MeterState& s) { s.online = online; s.clock = clock; });
        if (!online || !clock) continue;

        const Usage before = meterState().usage;
        const bool asked = requested;
        if (!asked && refused) continue;
        if (!shouldMeasure(before, cfg.settings, now, notBefore, asked)) continue;
        requested = false;

        update([](MeterState& s) { s.busy = true; });
        Answer a;
        const int status = ask(a);
        const int64_t at = time(nullptr);
        Serial.printf("meter: http %d, session %d (%.0f%%), week %d (%.0f%%), heap %u\n", status,
                      a.session, a.sessionPct, a.week, a.weekPct, (unsigned)ESP.getFreeHeap());
        if (status != 200 && a.bodyLen) Serial.printf("meter: %s\n", a.body);

        // A 429 for a limit that is used up carries the numbers as well.
        if ((status == 200 || status == 429) && (a.session || a.week)) {
            Usage u;
            u.valid = true;
            u.hasSession = a.session;
            u.sessionPct = a.sessionPct;
            u.weekPct = a.weekPct;
            u.sessionReset = a.sessionReset;
            u.weekReset = a.weekReset;
            u.measuredAt = at;
            failures = 0;
            refused = false;
            notBefore = at + cfg.settings.intervalMin * 60;
            update([&](MeterState& s) { s.usage = u; s.busy = false; s.error[0] = 0; });
            usageSave(u);
            continue;
        }
        failures++;
        refused = status == 401 || status == 403;
        notBefore = at + max(backoffSeconds(failures), a.retryAfter);
        update([&](MeterState& s) {
            s.busy = false;
            if (refused)            strlcpy(s.error, "Token geweigerd", sizeof(s.error));
            else if (status == 0)   strlcpy(s.error, "Geen verbinding met Anthropic", sizeof(s.error));
            else if (status == 200) strlcpy(s.error, "Antwoord zonder limieten", sizeof(s.error));
            else                    snprintf(s.error, sizeof(s.error), "Fout %d van Anthropic", status);
        });
    }
}

void meterStart(const Config& c, bool measureOnce) {
    cfg = c;
    requested = measureOnce;
    lock = xSemaphoreCreateMutex();
    state.usage = usageLoad();
    xTaskCreatePinnedToCore(task, "meter", 10240, nullptr, 1, nullptr, 0);
}
