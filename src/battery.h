#pragma once

#include <Arduino.h>
#include "config.h"

class Battery {
public:
    void init();
    int readPercent();
    int readMillivolts();
    void setCharging(bool charging);
    bool isCharging();

private:
    bool _charging = false;
    int _readRaw();
    int _mvToPercent(int mv);
    void _sample(int mv);

    static const int SAMPLE_COUNT = 8;
    static const unsigned long SAMPLE_INTERVAL_MS = 1000;
    int _samples[SAMPLE_COUNT] = {};
    int _sampleIdx = 0;
    int _sampleCount = 0;
    int _filteredMv = 0;
    unsigned long _lastSample = 0;
};

extern Battery battery;
