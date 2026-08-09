#include <unity.h>
#include "../src/config.h"

void setUp() {}
void tearDown() {}

// ---- page enum sanity ----
void test_page_count_matches_pages() {
    // 8 pages defined: CLOCK..NES
    TEST_ASSERT_EQUAL_INT(8, PAGE_COUNT);
    TEST_ASSERT_EQUAL_INT(7, PAGE_NES);
}

// ---- power log ----
void test_power_log_capacity() {
    TEST_ASSERT_EQUAL_INT(30, POWER_LOG_MAX);
    TEST_ASSERT_EQUAL_INT(1800000, POWER_ONLINE_SAVE_INTERVAL_MS);
    TEST_ASSERT_EQUAL_UINT32(1600000000, TS_VALID_THRESHOLD);
}

// ---- sleep timing ----
void test_sleep_timings() {
    TEST_ASSERT_EQUAL_INT(60000, SLEEP_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_INT(300000, DEEP_SLEEP_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_UINT64(1800000000ULL, PERIODIC_WAKE_INTERVAL_US);
    TEST_ASSERT_EQUAL_INT(60000, PERIODIC_WAKE_DURATION_MS);
}

// ---- display orientation ----
void test_display_horizontal_resolution() {
    // rotation 1: landscape 320x170
    TEST_ASSERT_EQUAL_INT(320, TFT_HOR_RES);
    TEST_ASSERT_EQUAL_INT(170, TFT_VER_RES);
}

// ---- battery curve constants ----
void test_battery_range() {
    TEST_ASSERT_EQUAL_INT(3300, BATTERY_MIN_MV);
    TEST_ASSERT_EQUAL_INT(4200, BATTERY_MAX_MV);
}



int main() {
    UNITY_BEGIN();
    RUN_TEST(test_page_count_matches_pages);
    RUN_TEST(test_power_log_capacity);
    RUN_TEST(test_sleep_timings);
    RUN_TEST(test_display_horizontal_resolution);
    RUN_TEST(test_battery_range);
    return UNITY_END();
}
