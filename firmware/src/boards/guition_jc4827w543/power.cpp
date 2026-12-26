#include "../../hal/power_hal.h"
#include "board.h"
#include <Arduino.h>

namespace CLAWD_BOARD {

// The battery connector's charger exposes nothing to the ESP32. Reporting USB
// power keeps the panel from idling off as if it ran on a battery.
//
// BOOT is the PWR button: short = released before PWR_LONG_MS, long = once
// when a hold crosses it, released = every release (hold-to-pair, main.cpp).
#define PWR_POLL_MS 50
#define PWR_LONG_MS 1500

static bool     pressed_flag, long_flag, released_flag;
static bool     was_down, long_fired;
static uint32_t down_ms, last_poll_ms;

void power_hal_init(void) { pinMode(BTN_PWR_GPIO, INPUT_PULLUP); }

void power_hal_tick(void) {
    const uint32_t now = millis();
    if (now - last_poll_ms < PWR_POLL_MS) return;
    last_poll_ms = now;
    const bool down = digitalRead(BTN_PWR_GPIO) == LOW;
    if (down && !was_down) {
        down_ms = now;
        long_fired = false;
    } else if (down && !long_fired && now - down_ms >= PWR_LONG_MS) {
        long_flag = long_fired = true;
    } else if (!down && was_down) {
        released_flag = true;
        if (!long_fired) pressed_flag = true;
    }
    was_down = down;
}

static bool take(bool& flag) {
    const bool was = flag;
    flag = false;
    return was;
}

int  power_hal_battery_pct(void)      { return -1; }
bool power_hal_is_charging(void)      { return false; }
bool power_hal_is_vbus_in(void)       { return true; }
bool power_hal_pwr_pressed(void)      { return take(pressed_flag); }
bool power_hal_pwr_long_pressed(void) { return take(long_flag); }
bool power_hal_pwr_released(void)     { return take(released_flag); }

}  // namespace CLAWD_BOARD
