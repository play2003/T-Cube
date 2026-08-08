#include "display.h"
#include "config.h"

static const uint8_t brightnessLevels[] = {15, 40, 80, 120, 180};
#define BRIGHTNESS_LEVELS (sizeof(brightnessLevels) / sizeof(brightnessLevels[0]))

Display display;

void Display::init() {
    pinMode(PIN_POWER_ON, OUTPUT);
    digitalWrite(PIN_POWER_ON, HIGH);

    _tft.init();
    _tft.setRotation(TFT_ROTATION);
    _tft.fillScreen(TFT_BLACK);

    ledcSetup(0, 10000, 8);
    ledcAttachPin(PIN_LCD_BL, 0);

    loadBrightness();

    lv_init();
    lv_disp_draw_buf_init(&_drawBuf, _buf, NULL, TFT_HOR_RES * 20);
    lv_disp_drv_init(&_dispDrv);
    _dispDrv.hor_res = TFT_HOR_RES;
    _dispDrv.ver_res = TFT_VER_RES;
    _dispDrv.flush_cb = _flushCb;
    _dispDrv.draw_buf = &_drawBuf;
    _dispDrv.user_data = this;
    lv_disp_drv_register(&_dispDrv);
}

void Display::setBrightness(uint8_t level) {
    _brightness = level;
    ledcWrite(0, level);
}

uint8_t Display::brightness() {
    return _brightness;
}

void Display::cycleBrightness() {
    _brightnessIdx = (_brightnessIdx + 1) % BRIGHTNESS_LEVELS;
    setBrightness(brightnessLevels[_brightnessIdx]);
    saveBrightness();
}

void Display::setBrightnessIndex(int idx) {
    if (idx < 0 || idx >= (int)BRIGHTNESS_LEVELS) return;
    _brightnessIdx = idx;
    setBrightness(brightnessLevels[_brightnessIdx]);
    saveBrightness();
}

int Display::brightnessIndex() {
    return _brightnessIdx;
}

void Display::saveBrightness() {
    _prefs.begin(NVS_NAMESPACE_INFO, false);
    _prefs.putInt(KEY_BRIGHTNESS, _brightnessIdx);
    _prefs.end();
}

void Display::loadBrightness() {
    _prefs.begin(NVS_NAMESPACE_INFO, true);
    _brightnessIdx = _prefs.getInt(KEY_BRIGHTNESS, 1);
    _prefs.end();
    if (_brightnessIdx < 0 || _brightnessIdx >= (int)BRIGHTNESS_LEVELS) {
        _brightnessIdx = 0;
    }
    _brightness = brightnessLevels[_brightnessIdx];
    ledcWrite(0, _brightness);
}

void Display::dim() {
    setBrightness(BRIGHTNESS_DIM);
}

void Display::undim() {
    setBrightness(brightnessLevels[_brightnessIdx]);
}

void Display::powerSave(bool on) {
    if (on) {
        _tft.writecommand(0x10);  // Sleep In
        _tft.fillScreen(TFT_BLACK);
        setBrightness(0);
    } else {
        _tft.writecommand(0x11);  // Sleep Out
        delay(5);
        setBrightness(brightnessLevels[_brightnessIdx]);
        lv_obj_invalidate(lv_scr_act());
    }
}

void Display::_flushCb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color) {
    if (nesActive) {
        lv_disp_flush_ready(drv);
        return;
    }
    Display *d = (Display *)drv->user_data;
    if (d != nullptr) {
        uint32_t w = (area->x2 - area->x1 + 1);
        uint32_t h = (area->y2 - area->y1 + 1);
        d->_tft.startWrite();
        d->_tft.setAddrWindow(area->x1, area->y1, w, h);
        d->_tft.pushColors((uint16_t *)&color->full, w * h, false);
        d->_tft.endWrite();
    }
    lv_disp_flush_ready(drv);
}