#pragma once
#include <lvgl.h>

class ScrollHelper {
public:
    void init(lv_obj_t *container);
    void reset();
    void tick();
    bool pageDown();
    bool pageUp();
    bool active() { return _container != nullptr; }

private:
    lv_obj_t *_container = nullptr;
    int _scrollY = 0;
    int _pauseTicks = 0;
    bool _atBottom = false;
};

extern ScrollHelper scrollHelper;
