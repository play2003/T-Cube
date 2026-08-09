#include <unity.h>
#include <cstring>
#include "Arduino.h"
#include "WebServer.h"
#include "../src/logger.cpp"

void setUp() {
    logClear();
    mockFailLocalTime(true);  // deterministic timestamp branch
    mockSetMillis(0);
}

void tearDown() {}

// ---- basic append/format ----
void test_log_append_and_get() {
    LOGI("Test", "hello %d", 42);
    String s = logGet();
    TEST_ASSERT_NOT_NULL(strstr(s.c_str(), "[I][Test] hello 42"));
}

void test_log_append_warn_error() {
    LOGW("T", "w %s", "x");
    LOGE("T", "err");
    String s = logGet();
    TEST_ASSERT_NOT_NULL(strstr(s.c_str(), "[W][T] w x"));
    TEST_ASSERT_NOT_NULL(strstr(s.c_str(), "[E][T] err"));
}

// ---- logClear ----
void test_log_clear() {
    LOGI("T", "x");
    logClear();
    TEST_ASSERT_EQUAL_INT(0, (int)logGet().length());
}

// ---- ring buffer overflow ----
void test_ring_buffer_overflow_keeps_recent() {
    // Each line ~20 bytes; 4096 buffer holds ~200 lines.
    // Append 1000 lines: must not grow unbounded; length <= LOG_BUF_SIZE-1
    for (int i = 0; i < 1000; i++) {
        LOGI("T", "line %d", i);
    }
    unsigned int len = logGet().length();
    TEST_ASSERT_TRUE(len > 0);
    TEST_ASSERT_TRUE(len < LOG_BUF_SIZE);  // never exceed cap
    // newest content must survive
    String s = logGet();
    TEST_ASSERT_TRUE(strstr(s.c_str(), "line 999") != nullptr);
}

// ---- timed format (local time valid) ----
void test_log_timestamp_with_rtc() {
    mockFailLocalTime(false);
    LOGI("T", "ts");
    String s = logGet();
    // format [HH:MM:SS.mmm]
    TEST_ASSERT_TRUE(s[0] == '[');
    TEST_ASSERT_TRUE(s[1] >= '0' && s[1] <= '9');
    TEST_ASSERT_TRUE(strstr(s.c_str(), ".000") != nullptr);
}

// ---- web routes ----
void test_logger_routes_registered() {
    WebServer server(80);
    loggerRegisterRoutes(server);
    TEST_ASSERT_TRUE(server.hasRoute("/log"));
    TEST_ASSERT_TRUE(server.hasRoute("/log/raw"));
    TEST_ASSERT_TRUE(server.hasRoute("/log/clear"));
}



int main() {
    UNITY_BEGIN();
    RUN_TEST(test_log_append_and_get);
    RUN_TEST(test_log_append_warn_error);
    RUN_TEST(test_log_clear);
    RUN_TEST(test_ring_buffer_overflow_keeps_recent);
    RUN_TEST(test_log_timestamp_with_rtc);
    RUN_TEST(test_logger_routes_registered);
    return UNITY_END();
}
