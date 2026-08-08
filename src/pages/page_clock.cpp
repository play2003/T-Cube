#include "page_clock.h"
#include "../config.h"
#include "../time_manager.h"
#include "../wifi_manager.h"
#include "../battery.h"
#include "../font_cn.h"
#include <lvgl.h>
#include <cstdio>

static lv_obj_t *timeLabel = nullptr;
static lv_obj_t *timeCont = nullptr;
static lv_obj_t *digitLabels[6] = {};
static lv_obj_t *dateLabel = nullptr;
static lv_obj_t *batteryLabel = nullptr;
static lv_obj_t *wifiLabel = nullptr;
static lv_obj_t *pageHint = nullptr;

static lv_style_t styleTime;
static lv_style_t styleDate;

static void _init_styles() {
    lv_style_init(&styleTime);
    lv_style_set_text_color(&styleTime, lv_color_white());
    lv_style_set_text_font(&styleTime, &lv_font_montserrat_48);
    lv_style_init(&styleDate);
    lv_style_set_text_color(&styleDate, lv_color_hex(0xaaaaaa));
    lv_style_set_text_font(&styleDate, &lv_font_montserrat_14);
}

void PageClock::create() {
    _init_styles();

    timeCont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(timeCont, 280, 55);
    lv_obj_align(timeCont, LV_ALIGN_CENTER, 0, -15);
    lv_obj_set_style_bg_opa(timeCont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(timeCont, 0, 0);
    lv_obj_set_style_pad_all(timeCont, 0, 0);
    lv_obj_clear_flag(timeCont, LV_OBJ_FLAG_SCROLLABLE);

    timeManager.update();
    int h = timeManager.hour();
    int m = timeManager.minute();
    int s = timeManager.second();
    char digits[7];
    snprintf(digits, sizeof(digits), "%02d%02d%02d", h, m, s);

    const int digitW = 32;
    const int colonW = 16;
    const int totalW = 6 * digitW + 2 * colonW;
    int x = (280 - totalW) / 2;

    for (int i = 0; i < 6; i++) {
        digitLabels[i] = lv_label_create(timeCont);
        lv_obj_add_style(digitLabels[i], &styleTime, 0);
        lv_obj_set_style_opa(digitLabels[i], LV_OPA_COVER, 0);
        lv_obj_set_width(digitLabels[i], digitW);
        lv_label_set_long_mode(digitLabels[i], LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_align(digitLabels[i], LV_TEXT_ALIGN_CENTER, 0);
        char buf[2] = {digits[i], 0};
        lv_label_set_text(digitLabels[i], buf);
        lv_obj_align(digitLabels[i], LV_ALIGN_LEFT_MID, x, 0);
        x += digitW;

        if (i == 1 || i == 3) {
            lv_obj_t *colon = lv_label_create(timeCont);
            lv_obj_add_style(colon, &styleTime, 0);
            lv_obj_set_width(colon, colonW);
            lv_label_set_long_mode(colon, LV_LABEL_LONG_CLIP);
            lv_obj_set_style_text_align(colon, LV_TEXT_ALIGN_CENTER, 0);
            lv_label_set_text(colon, ":");
            lv_obj_align(colon, LV_ALIGN_LEFT_MID, x, 0);
            x += colonW;
        }
    }

    dateLabel = lv_label_create(lv_scr_act());
    lv_obj_add_style(dateLabel, &styleDate, 0);
    lv_label_set_text(dateLabel, timeManager.dateString());
    lv_obj_align(dateLabel, LV_ALIGN_CENTER, 0, 25);

    batteryLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(batteryLabel, lv_color_hex(0x4CAF50), 0);
    lv_label_set_text(batteryLabel, "Bat: --%");
    lv_obj_align(batteryLabel, LV_ALIGN_TOP_LEFT, 5, 5);

    wifiLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(wifiLabel, &lv_font_montserrat_20, 0);
    lv_label_set_text(wifiLabel, "");
    lv_obj_align_to(wifiLabel, batteryLabel, LV_ALIGN_OUT_RIGHT_MID, 6, 0);

    pageHint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(pageHint, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(pageHint, &noto_cjk_l1_14px, 0);
    lv_label_set_text(pageHint, "1/6 时钟");
    lv_obj_align(pageHint, LV_ALIGN_BOTTOM_MID, 0, -5);
}

void PageClock::destroy() {
    for (int i = 0; i < 6; i++) digitLabels[i] = nullptr;
    timeLabel = nullptr;
    timeCont = nullptr;
    dateLabel = nullptr;
    batteryLabel = nullptr;
    wifiLabel = nullptr;
    pageHint = nullptr;
}

void PageClock::update() {
    static unsigned long lastBattery = 0;
    static int lastBat = 50;
    static char lastDigits[7] = "";

    if (!digitLabels[0]) return;

    unsigned long now = millis();
    timeManager.update();
    int h = timeManager.hour();
    int m = timeManager.minute();
    int s = timeManager.second();

    char digits[7];
    snprintf(digits, sizeof(digits), "%02d%02d%02d", h, m, s);

    if (strcmp(digits, lastDigits) != 0) {
        for (int i = 0; i < 6; i++) {
            if (digits[i] != lastDigits[i]) {
                char buf[2] = {digits[i], 0};
                lv_label_set_text(digitLabels[i], buf);
            }
        }
        strcpy(lastDigits, digits);
    }

    lv_label_set_text(dateLabel, timeManager.dateString());

    if (now - lastBattery >= 5000) {
        lastBattery = now;
        lastBat = battery.readPercent();
    }
    char batBuf[16];
    if (battery.isCharging()) {
        snprintf(batBuf, sizeof(batBuf), "%s %d%%", LV_SYMBOL_CHARGE, lastBat);
    } else {
        snprintf(batBuf, sizeof(batBuf), "Bat: %d%%", lastBat);
    }
    lv_label_set_text(batteryLabel, batBuf);

    lv_obj_align_to(wifiLabel, batteryLabel, LV_ALIGN_OUT_RIGHT_MID, 6, 0);
    if (wifiManager.isConnected()) {
        lv_label_set_text(wifiLabel, LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(wifiLabel, lv_color_hex(0x4CAF50), 0);
    } else {
        lv_label_set_text(wifiLabel, LV_SYMBOL_CLOSE);
        lv_obj_set_style_text_color(wifiLabel, lv_color_hex(0x666666), 0);
    }
}