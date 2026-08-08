#include "battery.h"

Battery battery;

// Li-ion discharge curve (mV -> SOC%), linear interpolation between points
static const int SOC_TABLE[][2] = {
    {4200, 100},
    {4100, 90},
    {4000, 80},
    {3900, 70},
    {3850, 62},
    {3800, 55},
    {3750, 47},
    {3700, 40},
    {3650, 32},
    {3600, 25},
    {3500, 15},
    {3400, 8},
    {3300, 0},
};
static const int SOC_TABLE_SIZE = sizeof(SOC_TABLE) / sizeof(SOC_TABLE[0]);

void Battery::init() {
    pinMode(PIN_BAT_VOLT, INPUT);
}

int Battery::_readRaw() {
    return analogReadMilliVolts(PIN_BAT_VOLT) * 2;
}

void Battery::_sample(int mv) {
    _samples[_sampleIdx] = mv;
    _sampleIdx = (_sampleIdx + 1) % SAMPLE_COUNT;
    if (_sampleCount < SAMPLE_COUNT) _sampleCount++;

    long sum = 0;
    for (int i = 0; i < _sampleCount; i++) sum += _samples[i];
    _filteredMv = (int)(sum / _sampleCount);
}

int Battery::readMillivolts() {
    unsigned long now = millis();
    if (now - _lastSample >= SAMPLE_INTERVAL_MS || _sampleCount == 0) {
        _lastSample = now;
        _sample(_readRaw());
    }
    return _filteredMv;
}

int Battery::_mvToPercent(int mv) {
    if (mv >= SOC_TABLE[0][0]) return SOC_TABLE[0][1];
    if (mv <= SOC_TABLE[SOC_TABLE_SIZE - 1][0]) return SOC_TABLE[SOC_TABLE_SIZE - 1][1];
    for (int i = 1; i < SOC_TABLE_SIZE; i++) {
        if (mv >= SOC_TABLE[i][0]) {
            int vHi = SOC_TABLE[i - 1][0], pctHi = SOC_TABLE[i - 1][1];
            int vLo = SOC_TABLE[i][0], pctLo = SOC_TABLE[i][1];
            long pct = pctLo + (long)(pctHi - pctLo) * (mv - vLo) / (vHi - vLo);
            return (int)pct;
        }
    }
    return 0;
}

int Battery::readPercent() {
    return _mvToPercent(readMillivolts());
}

void Battery::setCharging(bool charging) {
    _charging = charging;
}

bool Battery::isCharging() {
    return _charging;
}
