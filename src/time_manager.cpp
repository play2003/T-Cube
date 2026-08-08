#include <time.h>
#include "time_manager.h"

TimeManager timeManager;

void TimeManager::init() {
    configTime(TIMEZONE_OFFSET * 3600, 0, NTP_SERVER1, NTP_SERVER2);
}

bool TimeManager::syncNTP(bool wifiConnected) {
    if (!wifiConnected) return false;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        configTime(TIMEZONE_OFFSET * 3600, 0, NTP_SERVER1, NTP_SERVER2);
        delay(1000);
        if (!getLocalTime(&timeinfo)) return false;
    }

    _year = timeinfo.tm_year;
    _month = timeinfo.tm_mon + 1;
    _day = timeinfo.tm_mday;
    _hour = timeinfo.tm_hour;
    _minute = timeinfo.tm_min;
    _second = timeinfo.tm_sec;
    return true;
}

void TimeManager::update() {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        _year = timeinfo.tm_year;
        _month = timeinfo.tm_mon + 1;
        _day = timeinfo.tm_mday;
        _hour = timeinfo.tm_hour;
        _minute = timeinfo.tm_min;
        _second = timeinfo.tm_sec;
    }
    sprintf(_dateStr, "%04d-%02d-%02d", 1900 + _year, _month, _day);
    sprintf(_timeStr, "%02d:%02d:%02d", _hour, _minute, _second);
}

int TimeManager::hour() { return _hour; }
int TimeManager::minute() { return _minute; }
int TimeManager::second() { return _second; }
int TimeManager::year() { return 1900 + _year; }
int TimeManager::month() { return _month; }
int TimeManager::day() { return _day; }
const char* TimeManager::dateString() { return _dateStr; }
const char* TimeManager::timeString() { return _timeStr; }