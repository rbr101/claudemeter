#include <Arduino.h>
#include <lvgl.h>
#include "board.h"
#include "demo.h"
#include "ui.h"

static bool setupMode;

void setup() {
    Serial.begin(115200);
    const Config cfg = configLoad();
    boardInit();
    setupMode = flagTake(Flag::Setup) || !cfg.complete();
    if (setupMode) {
        const PortalInfo p = portalStart(cfg);
        uiSetup(p, cfg.complete());
    } else {
        uiMeter(cfg);
        meterStart(cfg, flagTake(Flag::MeasureOnce));
        uiUpdate(meterState());
    }
    lv_timer_handler();
    boardBrightness(cfg.brightness);
    Serial.printf("claudemeter %s, %s, heap %u, psram %u\n", APP_VERSION, setupMode ? "setup" : "meter",
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getPsramSize());
}

void loop() {
    static bool frozen;   // a demo scene is showing
    lv_timer_handler();
    if (setupMode) portalLoop();
    else if (!frozen) {
        static uint32_t last;
        if (millis() - last >= 250) {
            last = millis();
            uiUpdate(meterState());
        }
    }
    if (Serial.available()) {
        const int key = Serial.read();
        if (key == 's') boardScreenshot();
#ifdef DEMO
        else frozen = demoKey(key);
#endif
    }
    delay(5);
}
