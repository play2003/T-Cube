#pragma once

#include <Arduino.h>
#include "config.h"

class PageManager {
public:
    void init();
    void next();
    void goTo(int id);
    void refresh();
    void update();
    bool dispatchGamepad(uint8_t btn);
    int currentPage() { return _currentPage; }
    void resetTimer();
    void setAutoRotate(bool on) { _autoRotate = on; }
    bool autoRotate() { return _autoRotate; }

private:
    int _currentPage = PAGE_CLOCK;
    unsigned long _lastSwitch = 0;
    bool _autoRotate = true;
};

extern PageManager pageManager;