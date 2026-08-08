#include "scroll_helper.h"

ScrollHelper scrollHelper;

void ScrollHelper::init(lv_obj_t *container) {
    _container = container;
    _scrollY = 0;
    _pauseTicks = 10;
    _atBottom = false;
    lv_obj_update_layout(container);
    lv_obj_scroll_to_y(container, 0, LV_ANIM_OFF);
}

void ScrollHelper::reset() {
    _container = nullptr;
    _scrollY = 0;
    _pauseTicks = 0;
    _atBottom = false;
}

void ScrollHelper::tick() {
    if (!_container) return;
    if (_pauseTicks > 0) {
        _pauseTicks--;
        return;
    }

    if (_atBottom) {
        _atBottom = false;
        _scrollY = 0;
        lv_obj_scroll_to_y(_container, 0, LV_ANIM_ON);
        _pauseTicks = 10;
        return;
    }

    int maxScroll = lv_obj_get_scroll_top(_container) + lv_obj_get_scroll_bottom(_container);
    if (maxScroll <= 0) return;

    _scrollY++;
    if (_scrollY >= maxScroll) {
        _scrollY = maxScroll;
        lv_obj_scroll_to_y(_container, _scrollY, LV_ANIM_OFF);
        _atBottom = true;
        _pauseTicks = 20;
    } else {
        lv_obj_scroll_to_y(_container, _scrollY, LV_ANIM_OFF);
    }
}

bool ScrollHelper::pageDown() {
    if (!_container) return false;
    int maxScroll = lv_obj_get_scroll_top(_container) + lv_obj_get_scroll_bottom(_container);
    if (maxScroll <= 0) return false;

    _scrollY += 30;
    if (_scrollY >= maxScroll) {
        _scrollY = 0;
        lv_obj_scroll_to_y(_container, 0, LV_ANIM_ON);
        _pauseTicks = 5;
        _atBottom = false;
    } else {
        lv_obj_scroll_to_y(_container, _scrollY, LV_ANIM_ON);
        _pauseTicks = 0;
        _atBottom = false;
    }
    return true;
}

bool ScrollHelper::pageUp() {
    if (!_container) return false;
    int maxScroll = lv_obj_get_scroll_top(_container) + lv_obj_get_scroll_bottom(_container);
    if (maxScroll <= 0) return false;

    _scrollY -= 30;
    if (_scrollY < 0) _scrollY = 0;
    lv_obj_scroll_to_y(_container, _scrollY, LV_ANIM_ON);
    _pauseTicks = 5;
    _atBottom = false;
    return true;
}
