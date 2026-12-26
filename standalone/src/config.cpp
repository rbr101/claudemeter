#include "config.h"
#include <Preferences.h>

static const char* NS = "claudemeter";

Config configLoad() {
    Preferences p;
    Config c;
    if (!p.begin(NS, false)) return c;
    c.ssid = p.getString("ssid", "");
    c.password = p.getString("pass", "");
    c.token = p.getString("token", "");
    c.settings.autoStart = p.getBool("auto", false);
    c.settings.intervalMin = p.getInt("interval", 5);
    c.brightness = p.getUChar("bright", 200);
    return c;
}

void configSave(const Config& c) {
    Preferences p;
    p.begin(NS, false);
    p.putString("ssid", c.ssid);
    p.putString("pass", c.password);
    p.putString("token", c.token);
    p.putBool("auto", c.settings.autoStart);
    p.putInt("interval", c.settings.intervalMin);
    p.putUChar("bright", c.brightness);
}

// Kept so a restart knows whether a window is still running.
Usage usageLoad() {
    Preferences p;
    Usage u;
    if (p.begin(NS, false) && p.getBytesLength("usage") == sizeof(u)) p.getBytes("usage", &u, sizeof(u));
    return u;
}

void usageSave(const Usage& u) {
    Preferences p;
    p.begin(NS, false);
    p.putBytes("usage", &u, sizeof(u));
}

static const char* key(Flag f) { return f == Flag::Setup ? "f_setup" : "f_measure"; }

void flagSet(Flag f) {
    Preferences p;
    p.begin(NS, false);
    p.putBool(key(f), true);
}

bool flagTake(Flag f) {
    Preferences p;
    p.begin(NS, false);
    const bool set = p.getBool(key(f), false);
    if (set) p.remove(key(f));
    return set;
}
