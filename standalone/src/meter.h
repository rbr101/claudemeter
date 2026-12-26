#pragma once
#include "config.h"

// Wi-Fi, clock and measuring, on a task of its own so the screen never waits.

struct MeterState {
    Usage  usage;
    bool   online = false;      // Wi-Fi up
    bool   clock = false;       // time known
    bool   busy = false;        // a measurement is running
    char   error[48] = "";      // last failure, empty after a success
};

void       meterStart(const Config& c, bool measureOnce);
void       meterRequest();      // measure now, even if that starts a window
MeterState meterState();
