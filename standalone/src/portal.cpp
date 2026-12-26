#include "portal.h"
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>

static WebServer web(80);
static DNSServer dns;
static Config cfg;
static String networks;
static uint32_t restartAt;

static String esc(const String& s) {
    String o;
    for (char c : s) {
        if (c == '&') o += "&amp;";
        else if (c == '<') o += "&lt;";
        else if (c == '>') o += "&gt;";
        else if (c == '"') o += "&quot;";
        else if (c == '\'') o += "&#39;";
        else o += c;
    }
    return o;
}

static const char HEAD[] = R"(<!doctype html><html lang="nl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Claudemeter</title><style>
body{font:16px system-ui;background:#111214;color:#f2f2ee;max-width:26rem;margin:2rem auto;padding:0 1rem}
label{display:block;margin:1.2rem 0 .3rem}small{color:#9a9ca3;display:block;margin-top:.3rem}
input,select,textarea{box-sizing:border-box;width:100%;font:inherit;padding:.6rem;border-radius:.4rem;border:1px solid #4a4d55;background:#1d1f24;color:inherit}
input[type=checkbox]{width:auto;margin-right:.5rem}button{margin:1.6rem 0;width:100%;font:inherit;font-weight:600;padding:.8rem;border:0;border-radius:.4rem;background:#d97757;color:#111}
.e{background:#5a2523;padding:.7rem;border-radius:.4rem}</style><h1>Claudemeter</h1>)";

static void page(const String& error = "") {
    String h = HEAD;
    if (error.length()) h += "<p class=e>" + esc(error) + "</p>";
    h += "<form method=post action=/save autocomplete=off><label for=s>Wifi-netwerk</label>"
         "<input id=s name=ssid list=n maxlength=32 required value=\"" + esc(cfg.ssid) + "\"><datalist id=n>" + networks +
         "</datalist><small>Alleen 2,4 GHz</small><label for=p>Wifi-wachtwoord</label>"
         "<input id=p name=pass type=password maxlength=63>";
    if (cfg.ssid.length()) h += "<small>Leeg laten om het huidige te houden</small>";
    h += "<label for=t>Claude-token</label><textarea id=t name=token rows=4 spellcheck=false></textarea><small>";
    h += cfg.token.length() ? "Leeg laten om het huidige te houden"
                            : "Maak hem in de terminal met <b>claude setup-token</b>";
    h += "</small><label for=i>Meten</label><select id=i name=interval>";
    for (int m : {5, 10, 15, 30})
        h += "<option value=" + String(m) + (m == cfg.settings.intervalMin ? " selected" : "") + ">elke " + String(m) + " minuten</option>";
    h += "</select><label><input type=checkbox name=auto value=1";
    if (cfg.settings.autoStart) h += " checked";
    h += ">Zelf nieuwe 5-uursvensters starten</label><small>Uit: loopt er geen venster, dan wacht de meter tot je op Meet nu tikt.</small>"
         "<label for=b>Helderheid</label><input id=b name=bright type=range min=20 max=255 value=" + String(cfg.brightness) + ">"
         "<button>Opslaan en meten</button><small>Opslaan stuurt &eacute;&eacute;n kort bericht om je limieten te lezen. "
         "Dat start een 5-uursvenster als er nog geen loopt.</small></form>";
    web.send(200, "text/html; charset=utf-8", h);
}

// Copied from a terminal, the token can contain line breaks.
static String cleanToken(const String& raw) {
    String t;
    for (char c : raw) if (!isspace((unsigned char)c)) t += c;
    return t;
}

static bool tokenOk(const String& t) {
    if (!t.startsWith("sk-ant-oat") || t.length() < 40 || t.length() > 400) return false;
    for (char c : t) if (!isalnum((unsigned char)c) && c != '-' && c != '_') return false;
    return true;
}

static void save() {
    Config c = cfg;
    const String ssid = web.arg("ssid"), pass = web.arg("pass"), token = cleanToken(web.arg("token"));
    if (!ssid.length() || ssid.length() > 32) return page("Vul een wifi-netwerk in.");
    if (pass.length() || ssid != cfg.ssid) c.password = pass;
    c.ssid = ssid;
    if (token.length()) {
        if (!tokenOk(token)) return page("Dat is geen token van claude setup-token. Het begint met sk-ant-oat.");
        c.token = token;
    }
    if (!c.token.length()) return page("Vul een token in.");
    c.settings.intervalMin = constrain(web.arg("interval").toInt(), 5, 60);
    c.settings.autoStart = web.hasArg("auto");
    c.brightness = constrain(web.arg("bright").toInt(), 20, 255);
    configSave(c);
    flagSet(Flag::MeasureOnce);
    web.send(200, "text/html; charset=utf-8",
             String(HEAD) + "<p>Opgeslagen. De meter start opnieuw op en maakt verbinding met <b>" + esc(c.ssid) + "</b>.</p>");
    restartAt = millis() + 1500;
}

PortalInfo portalStart(const Config& current) {
    cfg = current;
    WiFi.mode(WIFI_AP_STA);
    const int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++)
        if (WiFi.SSID(i).length()) networks += "<option value=\"" + esc(WiFi.SSID(i)) + "\">";
    WiFi.scanDelete();

    char ssid[24], pass[9];
    snprintf(ssid, sizeof(ssid), "Claudemeter-%04X", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
    snprintf(pass, sizeof(pass), "%08lu", (unsigned long)(esp_random() % 100000000));   // new on every start
    WiFi.softAP(ssid, pass, 1, 0, 2);
    dns.start(53, "*", WiFi.softAPIP());
    web.on("/", HTTP_GET, [] { page(); });
    web.on("/save", HTTP_POST, save);
    // Any other address opens the page, so phones show it by themselves.
    web.onNotFound([] {
        web.sendHeader("Location", "http://192.168.4.1/");
        web.send(302, "text/plain", "");
    });
    web.begin();
    return {ssid, pass};
}

void portalLoop() {
    dns.processNextRequest();
    web.handleClient();
    if (restartAt && (int32_t)(millis() - restartAt) >= 0) ESP.restart();
}
