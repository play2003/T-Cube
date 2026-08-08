#include "page_manager.h"
#include "pages/page_clock.h"
#include "pages/page_schedule.h"
#include "pages/page_pet.h"
#include "pages/page_stickers.h"
#include "pages/page_message.h"
#include "pages/page_recipe.h"
#include "pages/page_weather.h"
#include "pages/page_nes.h"
#include "config.h"
#include <lvgl.h>

PageManager pageManager;

static void (*_createFuncs[PAGE_COUNT])() = {
    PageClock::create,
    PageSchedule::create,
    PagePet::create,
    PageStickers::create,
    PageMessage::create,
    PageRecipe::create,
    PageWeather::create,
    PageNes::create
};

static void (*_destroyFuncs[PAGE_COUNT])() = {
    PageClock::destroy,
    PageSchedule::destroy,
    PagePet::destroy,
    PageStickers::destroy,
    PageMessage::destroy,
    PageRecipe::destroy,
    PageWeather::destroy,
    PageNes::destroy
};

static void (*_updateFuncs[PAGE_COUNT])() = {
    PageClock::update,
    PageSchedule::update,
    PagePet::update,
    PageStickers::update,
    PageMessage::update,
    PageRecipe::update,
    PageWeather::update,
    PageNes::update
};

typedef bool (*GamepadHandler)(uint8_t);
static GamepadHandler _gamepadFuncs[PAGE_COUNT] = {
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

void PageManager::init() {
    _currentPage = PAGE_CLOCK;
    _lastSwitch = millis();
    _gamepadFuncs[PAGE_PET] = PagePet::onGamepad;
    _gamepadFuncs[PAGE_STICKERS] = PageStickers::onGamepad;
    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
    if (_createFuncs[_currentPage]) {
        _createFuncs[_currentPage]();
    }
}

void PageManager::goTo(int id) {
    if (id < 0 || id >= PAGE_COUNT) return;
    if (id == _currentPage) return;
    if (_destroyFuncs[_currentPage]) {
        _destroyFuncs[_currentPage]();
    }
    _currentPage = id;
    _autoRotate = true;
    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
    if (_createFuncs[_currentPage]) {
        _createFuncs[_currentPage]();
    }
    resetTimer();
}

void PageManager::next() {
    goTo((_currentPage + 1) % PAGE_COUNT);
}

void PageManager::resetTimer() {
    _lastSwitch = millis();
}

void PageManager::refresh() {
    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
    if (_createFuncs[_currentPage]) {
        _createFuncs[_currentPage]();
    }
}

void PageManager::update() {
    if (_updateFuncs[_currentPage]) {
        _updateFuncs[_currentPage]();
    }
    if (_autoRotate && millis() - _lastSwitch >= AUTO_ROTATE_INTERVAL_MS) {
        next();
    }
}

bool PageManager::dispatchGamepad(uint8_t btn) {
    if (_gamepadFuncs[_currentPage]) {
        return _gamepadFuncs[_currentPage](btn);
    }
    return false;
}