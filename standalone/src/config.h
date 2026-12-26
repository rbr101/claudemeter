#pragma once
#include <Arduino.h>
#include "policy.h"

#define APP_VERSION "0.1.0"
// Central European Time, with daylight saving.
#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"

struct Config {
    String   ssid, password, token;
    Settings settings;
    uint8_t  brightness = 200;
    bool complete() const { return ssid.length() && token.length(); }
};

Config configLoad();
void   configSave(const Config& c);
Usage  usageLoad();
void   usageSave(const Usage& u);

// One-shot flags that survive a restart. take() reads and clears.
enum class Flag { Setup, MeasureOnce };
void flagSet(Flag f);
bool flagTake(Flag f);
