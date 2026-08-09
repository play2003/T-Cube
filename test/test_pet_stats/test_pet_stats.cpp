#include <unity.h>
#include "Arduino.h"
#include "Preferences.h"
#include "../src/logger.cpp"
#include "../src/pet_stats.cpp"

void setUp() {
    Preferences::mockWipeAll();
    petStats = PetStatsManager();
}

void tearDown() {}

// ---- default values after load ----
void test_init_defaults() {
    petStats.init();
    PetStats s = petStats.get();
    TEST_ASSERT_EQUAL_UINT8(80, s.hunger);
    TEST_ASSERT_EQUAL_UINT8(70, s.happy);
    TEST_ASSERT_EQUAL_UINT8(10, s.iq);
    TEST_ASSERT_EQUAL_UINT8(90, s.health);
}

// ---- clamp at 100 ----
void test_feed_clamps_at_100() {
    petStats.init();
    petStats.feed(50);   // 80+50=130 -> 100
    TEST_ASSERT_EQUAL_UINT8(100, petStats.get().hunger);
    petStats.feed(50);   // stays 100
    TEST_ASSERT_EQUAL_UINT8(100, petStats.get().hunger);
}

void test_play_clamps_at_100() {
    petStats.init();
    petStats.play(50);   // 70+50=120 -> 100
    TEST_ASSERT_EQUAL_UINT8(100, petStats.get().happy);
}

void test_learn_clamps_at_100() {
    petStats.init();
    petStats.learn(100); // 10+100=110 -> 100
    TEST_ASSERT_EQUAL_UINT8(100, petStats.get().iq);
}

void test_rest_clamps_at_100() {
    petStats.init();
    petStats.rest(30);   // 90+30=120 -> 100
    TEST_ASSERT_EQUAL_UINT8(100, petStats.get().health);
}

// ---- decay logic ----
void test_decay_normal() {
    petStats.init();
    petStats.decay();
    PetStats s = petStats.get();
    TEST_ASSERT_EQUAL_UINT8(79, s.hunger);   // 80-1
    TEST_ASSERT_EQUAL_UINT8(69, s.happy);    // 70-1
    TEST_ASSERT_EQUAL_UINT8(90, s.health);   // untouched (>=20)
}

void test_decay_health_drops_when_hungry_or_sad() {
    petStats.init();
    // 50 decays: hunger 80->30, happy 70->20, no health loss
    for (int i = 0; i < 50; i++) petStats.decay();
    TEST_ASSERT_EQUAL_UINT8(30, petStats.get().hunger);
    TEST_ASSERT_EQUAL_UINT8(20, petStats.get().happy);
    TEST_ASSERT_EQUAL_UINT8(90, petStats.get().health);

    // 51st decay: happy 19 < 20 -> health drops by 2
    petStats.decay();
    TEST_ASSERT_EQUAL_UINT8(19, petStats.get().happy);
    TEST_ASSERT_EQUAL_UINT8(88, petStats.get().health);
}

void test_decay_health_floor() {
    petStats.init();
    // Drive to zero
    for (int i = 0; i < 300; i++) petStats.decay();
    PetStats s = petStats.get();
    TEST_ASSERT_EQUAL_UINT8(0, s.hunger);
    TEST_ASSERT_EQUAL_UINT8(0, s.happy);
    TEST_ASSERT_EQUAL_UINT8(0, s.health);
    // Further decay must not underflow (uint8)
    petStats.decay();
    TEST_ASSERT_EQUAL_UINT8(0, petStats.get().hunger);
    TEST_ASSERT_EQUAL_UINT8(0, petStats.get().health);
}

// ---- persistence ----
void test_save_and_reload() {
    petStats.init();
    petStats.feed(20);  // hunger 80+20=100 saved
    petStats.play(10); // happy 70+10=80 saved

    PetStatsManager fresh;
    fresh.init();       // reload from (mocked) NVS
    TEST_ASSERT_EQUAL_UINT8(100, fresh.get().hunger);
    TEST_ASSERT_EQUAL_UINT8(80, fresh.get().happy);
}

void test_load_defaults_when_empty() {
    PetStatsManager fresh;
    fresh.init();
    TEST_ASSERT_EQUAL_UINT8(80, fresh.get().hunger);
}



int main() {
    UNITY_BEGIN();
    RUN_TEST(test_init_defaults);
    RUN_TEST(test_feed_clamps_at_100);
    RUN_TEST(test_play_clamps_at_100);
    RUN_TEST(test_learn_clamps_at_100);
    RUN_TEST(test_rest_clamps_at_100);
    RUN_TEST(test_decay_normal);
    RUN_TEST(test_decay_health_drops_when_hungry_or_sad);
    RUN_TEST(test_decay_health_floor);
    RUN_TEST(test_save_and_reload);
    RUN_TEST(test_load_defaults_when_empty);
    return UNITY_END();
}
