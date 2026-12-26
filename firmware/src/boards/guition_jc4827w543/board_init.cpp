#include "board.h"
#include <Arduino.h>
#include <Wire.h>

namespace CLAWD_BOARD {

// The GT911 latches its I2C address from INT when reset is released: held low,
// it takes 0x5D. touch.cpp still probes both.
static void touch_reset(void) {
    pinMode(TP_RST, OUTPUT);
    pinMode(TP_INT, OUTPUT);
    digitalWrite(TP_INT, LOW);
    digitalWrite(TP_RST, LOW);
    delay(11);
    digitalWrite(TP_RST, HIGH);
    delay(6);
    pinMode(TP_INT, INPUT);
    delay(51);
}

void board_init(void) {
    touch_reset();
    Wire.begin(IIC_SDA, IIC_SCL, 400000UL);
}

}  // namespace CLAWD_BOARD
