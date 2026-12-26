#pragma once
#include <stdint.h>

// Guition JC4827W543C: ESP32-S3-WROOM-1-N4R8, NV3041A 480x272 over QSPI, GT911 touch.
constexpr int SCREEN_W = 480, SCREEN_H = 272;

void boardInit();                    // display, backlight, touch and LVGL
void boardBrightness(uint8_t level);
void boardScreenshot();              // the screen as raw RGB565 on the serial port
