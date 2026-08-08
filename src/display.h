#pragma once

#include <TFT_eSPI.h>
#include <lvgl.h>
#include <Preferences.h>
#include "config.h"

#define BRIGHTNESS_FULL 150
#define BRIGHTNESS_DIM  10

class Display {
public:
    void init();
    void setBrightness(uint8_t level);
    uint8_t brightness();
    void cycleBrightness();
    void setBrightnessIndex(int idx);
    int brightnessIndex();
    void saveBrightness();
    void loadBrightness();
    void powerSave(bool on);
    void dim();
    void undim();

    TFT_eSPI &tft() { return _tft; }

private:
    TFT_eSPI _tft;
    lv_disp_draw_buf_t _drawBuf;
    lv_color_t _buf[TFT_HOR_RES * 20];
    lv_disp_drv_t _dispDrv;
    uint8_t _brightness = BRIGHTNESS_FULL;
    uint8_t _brightnessIdx = 0;
    Preferences _prefs;
    static void _flushCb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color);
};

extern Display display;

extern volatile bool nesActive;