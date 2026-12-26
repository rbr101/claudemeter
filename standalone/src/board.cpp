#include "board.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <lvgl.h>

constexpr int PIN_BL = 1, PIN_SDA = 8, PIN_SCL = 4, PIN_TP_INT = 3, PIN_TP_RST = 38;
constexpr uint8_t GT911 = 0x5D;

static Arduino_ESP32QSPI bus(45 /* cs */, 47 /* sck */, 21, 48, 40, 39 /* d0..d3 */);
static Arduino_NV3041A gfx(&bus, GFX_NOT_DEFINED, 0, true /* IPS */);

void boardBrightness(uint8_t level) { ledcWrite(PIN_BL, level); }

static void flush(lv_display_t* d, const lv_area_t* a, uint8_t* px) {
    gfx.draw16bitRGBBitmap(a->x1, a->y1, (uint16_t*)px, a->x2 - a->x1 + 1, a->y2 - a->y1 + 1);
    lv_display_flush_ready(d);
}

// The panel takes pixels in pairs.
static void evenArea(lv_event_t* e) {
    lv_area_t* a = (lv_area_t*)lv_event_get_param(e);
    a->x1 &= ~1; a->y1 &= ~1; a->x2 |= 1; a->y2 |= 1;
}

// INT held low while reset is released selects address 0x5D.
static void touchReset() {
    pinMode(PIN_TP_RST, OUTPUT);
    pinMode(PIN_TP_INT, OUTPUT);
    digitalWrite(PIN_TP_INT, LOW);
    digitalWrite(PIN_TP_RST, LOW);
    delay(11);
    digitalWrite(PIN_TP_RST, HIGH);
    delay(6);
    pinMode(PIN_TP_INT, INPUT);
    delay(51);
}

static bool gtRead(uint16_t reg, uint8_t* buf, size_t n) {
    Wire.beginTransmission(GT911);
    Wire.write(reg >> 8);
    Wire.write(reg & 0xFF);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(GT911, n) != n) return false;
    return Wire.readBytes(buf, n) == n;
}

// 0x814E: bit 7 = new sample, low bits = fingers. First point at 0x8150, little endian.
static void touchRead(lv_indev_t*, lv_indev_data_t* data) {
    static bool down = false;
    static uint16_t x = 0, y = 0;
    uint8_t status = 0;
    if (gtRead(0x814E, &status, 1) && (status & 0x80)) {
        uint8_t p[4];
        down = (status & 0x0F) && gtRead(0x8150, p, 4);
        if (down) {
            x = p[0] | p[1] << 8;
            y = p[2] | p[3] << 8;
        }
        Wire.beginTransmission(GT911);
        Wire.write(0x81); Wire.write(0x4E); Wire.write(0);
        Wire.endTransmission();
    }
    data->point.x = min<int>(x, SCREEN_W - 1);
    data->point.y = min<int>(y, SCREEN_H - 1);
    data->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void boardInit() {
    ledcAttach(PIN_BL, 5000, 8);
    boardBrightness(0);          // dark until there is a picture
    gfx.begin(32000000);
    gfx.fillScreen(0);

    touchReset();
    Wire.begin(PIN_SDA, PIN_SCL, 400000);

    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return millis(); });
    static uint16_t buf[SCREEN_W * 40];
    lv_display_t* d = lv_display_create(SCREEN_W, SCREEN_H);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(d, flush);
    lv_display_set_buffers(d, buf, nullptr, sizeof(buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_add_event_cb(d, evenArea, LV_EVENT_INVALIDATE_AREA, nullptr);
    lv_indev_t* touch = lv_indev_create();
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch, touchRead);
}

void boardScreenshot() {
    lv_draw_buf_t* shot = lv_snapshot_take(lv_screen_active(), LV_COLOR_FORMAT_RGB565);
    if (!shot) { Serial.println("SHOT_ERR"); return; }
    Serial.printf("SHOT %d %d\n", SCREEN_W, SCREEN_H);
    for (int y = 0; y < SCREEN_H; y++) Serial.write(shot->data + y * shot->header.stride, SCREEN_W * 2);
    Serial.println("\nSHOT_END");
    lv_draw_buf_destroy(shot);
}
