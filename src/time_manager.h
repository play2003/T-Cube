#pragma once

#include <Arduino.h>
#include "config.h"

class TimeManager {
public:
    void init();
    bool syncNTP(bool wifiConnected);
    void update();
    int hour();
    int minute();
    int second();
    int year();
    int month();
    int day();
    const char* dateString();
    const char* timeString();

private:
    int _hour = 0, _minute = 0, _second = 0;
    int _year = 0, _month = 0, _day = 0;
    char _dateStr[20], _timeStr[9];
};

extern TimeManager timeManager;