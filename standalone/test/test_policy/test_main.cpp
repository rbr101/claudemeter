#include <unity.h>
#include "../../src/policy.h"

void setUp() {}
void tearDown() {}

static const int64_t T = 1800000000;
static Usage running(int64_t resetIn, int64_t age) {
    Usage u;
    u.valid = u.hasSession = true;
    u.sessionPct = 40; u.weekPct = 20;
    u.sessionReset = T + resetIn; u.weekReset = T + 86400; u.measuredAt = T - age;
    return u;
}

static void measures_inside_a_window() {
    TEST_ASSERT_TRUE(shouldMeasure(running(3600, 300), {}, T, 0, false));
    TEST_ASSERT_FALSE(shouldMeasure(running(3600, 299), {}, T, 0, false));
}
static void never_starts_a_window_by_itself() {
    TEST_ASSERT_FALSE(shouldMeasure(running(-1, 9999), {}, T, 0, false));
    TEST_ASSERT_FALSE(shouldMeasure(running(RESET_MARGIN_S, 9999), {}, T, 0, false));
    TEST_ASSERT_FALSE(shouldMeasure(Usage{}, {}, T, 0, false));
}
static void starts_one_when_asked_or_allowed() {
    TEST_ASSERT_TRUE(shouldMeasure(Usage{}, {}, T, 0, true));
    TEST_ASSERT_TRUE(shouldMeasure(running(-1, 9999), {true, 5}, T, 0, false));
}
static void plan_without_session_limit() {
    Usage u = running(0, 600);
    u.hasSession = false;
    TEST_ASSERT_TRUE(shouldMeasure(u, {}, T, 0, false));
}
static void waits_after_failures() {
    TEST_ASSERT_FALSE(shouldMeasure(running(3600, 600), {}, T, T + 1, false));
    TEST_ASSERT_EQUAL(60, backoffSeconds(1));
    TEST_ASSERT_EQUAL(960, backoffSeconds(5));
    TEST_ASSERT_EQUAL(1800, backoffSeconds(50));
}
static void empties_after_reset() {
    const Usage u = running(-1, 600);
    TEST_ASSERT_EQUAL_FLOAT(0, sessionNow(u, T));
    TEST_ASSERT_EQUAL_FLOAT(20, weekNow(u, T));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(measures_inside_a_window);
    RUN_TEST(never_starts_a_window_by_itself);
    RUN_TEST(starts_one_when_asked_or_allowed);
    RUN_TEST(plan_without_session_limit);
    RUN_TEST(waits_after_failures);
    RUN_TEST(empties_after_reset);
    return UNITY_END();
}
