#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include "config.h"

struct PowerBootRecord {
    uint32_t timestamp;  // unix time, 0 = NTP not synced yet
    uint16_t battMv;     // battery voltage at boot
    uint8_t reason;      // 0=power on, 1=brownout, 2=other
    uint8_t reserved;
};

class PowerManager {
public:
    void init();
    void update();
    void enterSleep();
    void wake();
    bool isAwake();
    void setSleepTimeout(unsigned long ms);
    void resetActivityTimer();
    bool wasSleeping();
    void setCpuFreq(uint32_t mhz);
    uint32_t cpuFreq();
    bool isPeriodicWake() { return _periodicWake; }
    bool isUsbPowered();

    // Power log API
    void registerRoutes(WebServer &server);
    void onTimeSynced();                    // call after NTP sync to backfill timestamps
    int bootTotal() { return _bootTotal; }
    uint32_t lastOnlineTs() { return _lastOnlineTs; }
    int bootLogCount() { return _logCount; }
    bool getBootRecord(int idx, PowerBootRecord &rec);
    int currentBattMv();

private:
    void _loadLog();
    void _saveLog();
    void _appendBootRecord(const PowerBootRecord &rec);
    void _saveLastOnline();
    Preferences _prefs;
    PowerBootRecord _log[POWER_LOG_MAX];
    int _logCount = 0;
    uint32_t _bootTotal = 0;
    uint32_t _lastOnlineTs = 0;
    unsigned long _lastOnlineSave = 0;

    bool _awake = true;
    unsigned long _sleepTimeout = SLEEP_TIMEOUT_MS;
    unsigned long _lastActivity = 0;
    uint32_t _currentFreq = 240;
    bool _justWoke = false;
    unsigned long _periodicWakeEnd = 0;
    bool _periodicWake = false;
    uint32_t _lastSofFrame = 0;
    unsigned long _lastUsbCheck = 0;
    bool _usbPowered = false;
};

extern PowerManager powerManager;
