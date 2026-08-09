#include <unity.h>
#define private public
#include "../src/battery.cpp"
#undef private

void setUp() {
    battery = Battery();  // fresh instance
}

void tearDown() {}

// ---- SOC lookup table boundaries ----
void test_soc_upper_boundary() {
    TEST_ASSERT_EQUAL_INT(100, battery._mvToPercent(4200));
}

void test_soc_over_4200_clamped() {
    TEST_ASSERT_EQUAL_INT(100, battery._mvToPercent(4250));
}

void test_soc_lower_boundary() {
    TEST_ASSERT_EQUAL_INT(0, battery._mvToPercent(3300));
}

void test_soc_below_3300_clamped() {
    TEST_ASSERT_EQUAL_INT(0, battery._mvToPercent(3000));
}

void test_soc_exact_table_points() {
    TEST_ASSERT_EQUAL_INT(100, battery._mvToPercent(4200));
    TEST_ASSERT_EQUAL_INT(90, battery._mvToPercent(4100));
    TEST_ASSERT_EQUAL_INT(80, battery._mvToPercent(4000));
    TEST_ASSERT_EQUAL_INT(70, battery._mvToPercent(3900));
    TEST_ASSERT_EQUAL_INT(62, battery._mvToPercent(3850));
    TEST_ASSERT_EQUAL_INT(55, battery._mvToPercent(3800));
    TEST_ASSERT_EQUAL_INT(47, battery._mvToPercent(3750));
    TEST_ASSERT_EQUAL_INT(40, battery._mvToPercent(3700));
    TEST_ASSERT_EQUAL_INT(32, battery._mvToPercent(3650));
    TEST_ASSERT_EQUAL_INT(25, battery._mvToPercent(3600));
    TEST_ASSERT_EQUAL_INT(15, battery._mvToPercent(3500));
    TEST_ASSERT_EQUAL_INT(8, battery._mvToPercent(3400));
}

void test_soc_interpolation_midpoint() {
    // 4150 is midpoint of 4100(90)..4200(100) -> 95
    TEST_ASSERT_EQUAL_INT(95, battery._mvToPercent(4150));
    // 3950 midpoint of 3900(70)..4000(80) -> 75
    TEST_ASSERT_EQUAL_INT(75, battery._mvToPercent(3950));
    // 3550 midpoint of 3500(15)..3600(25) -> 20
    TEST_ASSERT_EQUAL_INT(20, battery._mvToPercent(3550));
    // 3350 midpoint of 3300(0)..3400(8) -> 4
    TEST_ASSERT_EQUAL_INT(4, battery._mvToPercent(3350));
}

void test_soc_file_split() {
    // 3851: between 3900(70) and 3850(62): 1/50 of 8 -> 62
    TEST_ASSERT_EQUAL_INT(62, battery._mvToPercent(3851));
    // 3750 exact
    TEST_ASSERT_EQUAL_INT(47, battery._mvToPercent(3750));
}

// ---- running average filter ----
void test_filter_single_sample() {
    battery._sample(4000);
    TEST_ASSERT_EQUAL_INT(4000, battery._filteredMv);
}

void test_filter_average_of_two() {
    battery._sample(3800);
    battery._sample(4000);
    TEST_ASSERT_EQUAL_INT(3900, battery._filteredMv);
}

void test_filter_fills_ring() {
    for (int i = 0; i < 8; i++) battery._sample(4000);
    TEST_ASSERT_EQUAL_INT(4000, battery._filteredMv);
    // ring full: no change with more identical samples
    battery._sample(4000);
    TEST_ASSERT_EQUAL_INT(4000, battery._filteredMv);
}

void test_filter_mixed_window() {
    for (int i = 0; i < 4; i++) battery._sample(4000);
    for (int i = 0; i < 4; i++) battery._sample(3600);
    // window avg = (4*4000 + 4*3600)/8
    TEST_ASSERT_EQUAL_INT(3800, battery._filteredMv);
}

// ---- charging state ----
void test_charging_flag() {
    battery.setCharging(true);
    TEST_ASSERT_TRUE(battery.isCharging());
    battery.setCharging(false);
    TEST_ASSERT_FALSE(battery.isCharging());
}



int main() {
    UNITY_BEGIN();
    RUN_TEST(test_soc_upper_boundary);
    RUN_TEST(test_soc_over_4200_clamped);
    RUN_TEST(test_soc_lower_boundary);
    RUN_TEST(test_soc_below_3300_clamped);
    RUN_TEST(test_soc_exact_table_points);
    RUN_TEST(test_soc_interpolation_midpoint);
    RUN_TEST(test_soc_file_split);
    RUN_TEST(test_filter_single_sample);
    RUN_TEST(test_filter_average_of_two);
    RUN_TEST(test_filter_fills_ring);
    RUN_TEST(test_filter_mixed_window);
    RUN_TEST(test_charging_flag);
    return UNITY_END();
}
