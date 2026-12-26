#ifdef DEMO
#include "demo.h"
#include <HTTPClient.h>
#include <esp_rom_crc.h>
#include <lvgl.h>
#include <sys/time.h>
#include "ui.h"

// Line "METHOD PATH BODY" from the serial port, sent to our own web server.
static void request(void* arg) {
    String line = *(String*)arg;
    delete (String*)arg;
    const int a = line.indexOf(' '), b = line.indexOf(' ', a + 1);
    const String method = line.substring(0, a), path = line.substring(a + 1, b), body = line.substring(b + 1);
    HTTPClient http;
    const char* keep[] = {"Location"};
    http.begin("http://127.0.0.1" + path);
    http.collectHeaders(keep, 1);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    const int status = method == "POST" ? http.POST(body) : http.GET();
    const String answer = http.getString();
    // The checksum tells a page that arrived damaged over USB from one that was served damaged.
    Serial.printf("HTTP %d %u %08lx %s\n", status, (unsigned)answer.length(),
                  (unsigned long)esp_rom_crc32_le(0, (const uint8_t*)answer.c_str(), answer.length()),
                  http.header("Location").c_str());
    Serial.print(answer);
    Serial.print("\nHTTP_END\n");
    http.end();
    vTaskDelete(nullptr);
}

bool demoKey(int key) {
    static bool showing;
    if (key == 'h') {
        Serial.setTimeout(2000);
        xTaskCreate(request, "request", 8192, new String(Serial.readStringUntil('\n')), 1, nullptr);
        return showing;
    }
    if (key < '1' || key > '9') return showing;

    setenv("TZ", TIMEZONE, 1);
    tzset();
    const int64_t now = 1798286520;   // Saturday 26 December 2026, 13:02
    const timeval tv = {(time_t)now, 0};
    settimeofday(&tv, nullptr);

    Config c;
    c.ssid = "Thuisnetwerk";
    MeterState s;
    s.online = s.clock = true;
    Usage& u = s.usage;
    u.valid = u.hasSession = true;
    u.sessionPct = 42;
    u.sessionReset = now + 2 * 3600 + 14 * 60;
    u.weekPct = 18;
    u.weekReset = now + 3 * 86400 + 5 * 3600;
    u.measuredAt = now - 180;
    switch (key) {
        case '2': u.sessionPct = 100; u.weekPct = 78; break;
        case '3': u.sessionReset = now - 60; break;
        case '4': u.hasSession = false; break;
        case '5': strlcpy(s.error, "Token geweigerd", sizeof(s.error)); break;
        case '6': s.online = s.clock = false; break;
        case '7': u = Usage(); break;
        case '8': s.busy = true; u.sessionReset = now + 90; break;
        case '9': s.online = false; c.ssid = "Een heel lange netwerknaam van 32"; break;
    }
    uiMeter(c);
    uiUpdate(s);
    lv_timer_handler();
    showing = true;
    return true;
}
#endif
