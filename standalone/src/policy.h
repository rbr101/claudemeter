#pragma once
#include <stdint.h>

// When may the meter send a message? Reading the limits costs one tiny message,
// and a message starts a 5-hour window when none is running. So on its own the
// meter only measures inside a running window. Pure, tested on the host.

struct Usage {
    bool    valid = false;
    bool    hasSession = false;   // false on a plan without a 5-hour limit
    float   sessionPct = 0, weekPct = 0;
    int64_t sessionReset = 0, weekReset = 0;   // unix seconds
    int64_t measuredAt = 0;
};

struct Settings {
    bool autoStart = false;       // may the meter start a window by itself?
    int  intervalMin = 5;
};

// A message sent just before the reset can be counted after it.
constexpr int64_t RESET_MARGIN_S = 120;

inline bool windowRunning(const Usage& u, int64_t now) {
    return u.valid && u.hasSession && u.sessionReset > now;
}

// Would a message now (possibly) start a new window?
inline bool wouldStartWindow(const Usage& u, int64_t now) {
    if (u.valid && !u.hasSession) return false;
    return !windowRunning(u, now) || u.sessionReset - now <= RESET_MARGIN_S;
}

inline bool shouldMeasure(const Usage& u, const Settings& s, int64_t now,
                          int64_t notBefore, bool requested) {
    if (requested) return true;
    if (now < notBefore) return false;
    if (u.valid && now - u.measuredAt < s.intervalMin * 60) return false;
    return s.autoStart || !wouldStartWindow(u, now);
}

// Percentages as they stand now: a window past its reset is empty again.
inline float sessionNow(const Usage& u, int64_t now) { return windowRunning(u, now) ? u.sessionPct : 0; }
inline float weekNow(const Usage& u, int64_t now)    { return u.weekReset > now ? u.weekPct : 0; }

// Seconds to wait after the n-th failure in a row: 1, 2, 4 ... 30 minutes.
inline int backoffSeconds(int failures) {
    if (failures < 1) return 0;
    const int m = failures > 5 ? 30 : 1 << (failures - 1);
    return (m > 30 ? 30 : m) * 60;
}
