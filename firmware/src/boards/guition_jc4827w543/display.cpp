#include "../../hal/display_hal.h"
#include "board.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

namespace CLAWD_BOARD {

static Arduino_DataBus* bus;
static Arduino_GFX* gfx;

void display_hal_init(void) {
    bus = new Arduino_ESP32QSPI(
        LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
    gfx = new Arduino_NV3041A(bus, GFX_NOT_DEFINED /* RST */, 0 /* rotation */,
                              true /* IPS */);
}

void display_hal_begin(void) {
    // Backlight off until the frame is black, or power-up noise shows.
    ledcAttach(LCD_BL, 5000, 8);
    ledcWrite(LCD_BL, 0);
    gfx->begin(32000000);
    gfx->fillScreen(0x0000);
    ledcWrite(LCD_BL, 200);
}

void display_hal_set_brightness(uint8_t level) { ledcWrite(LCD_BL, level); }

void display_hal_draw_bitmap(int32_t x, int32_t y, int32_t w, int32_t h,
                             const uint16_t* pixels) {
    gfx->draw16bitRGBBitmap(x, y, const_cast<uint16_t*>(pixels), w, h);
}

void display_hal_tick(void) {}

void display_hal_round_area(int32_t* x1, int32_t* y1, int32_t* x2, int32_t* y2) {
    // Quad writes go out in whole pixel pairs.
    *x1 &= ~1;
    *y1 &= ~1;
    *x2 |= 1;
    *y2 |= 1;
}

}  // namespace CLAWD_BOARD
