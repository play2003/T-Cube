#include "page_weather.h"
#include "../config.h"
#include "../web_content.h"
#include "../font_cn.h"
#include <lvgl.h>
#include <cstdio>
#include <cstring>

static lv_obj_t *titleLabel = nullptr;
static lv_obj_t *locLabel = nullptr;
static lv_obj_t *tempLabel = nullptr;
static lv_obj_t *condLabel = nullptr;
static lv_obj_t *hintLabel = nullptr;

static const char *_condToSymbol(const char *cond) {
    if (strcmp(cond, "晴") == 0) return LV_SYMBOL_OK " 晴";
    if (strcmp(cond, "阴") == 0) return LV_SYMBOL_CLOSE " 阴";
    if (strcmp(cond, "雨") == 0) return LV_SYMBOL_WARNING " 雨";
    return cond;
}

void PageWeather::create() {
    titleLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(titleLabel, lv_color_white(), 0);
    lv_obj_set_style_text_font(titleLabel, &noto_cjk_l1_20px, 0);
    lv_label_set_text(titleLabel, "天气");
    lv_obj_align(titleLabel, LV_ALIGN_TOP_MID, 0, 5);

    locLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(locLabel, lv_color_hex(0x888888), 0);
    lv_obj_set_style_text_font(locLabel, &noto_cjk_l1_14px, 0);
    lv_obj_align(locLabel, LV_ALIGN_TOP_MID, 0, 28);

    tempLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(tempLabel, lv_color_white(), 0);
    lv_obj_set_style_text_font(tempLabel, &lv_font_montserrat_48, 0);
    lv_obj_align(tempLabel, LV_ALIGN_CENTER, 0, -20);

    condLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(condLabel, lv_color_hex(0x00BCD4), 0);
    lv_obj_set_style_text_font(condLabel, &noto_cjk_l1_20px, 0);
    lv_obj_align(condLabel, LV_ALIGN_CENTER, 0, 25);

    char tempBuf[16];
    char condBuf[32];
    char locBuf[32];
    webContent.getWeather(tempBuf, sizeof(tempBuf), condBuf, sizeof(condBuf), locBuf, sizeof(locBuf));

    if (strlen(locBuf) > 0) {
        lv_label_set_text(locLabel, locBuf);
    } else {
        lv_label_set_text(locLabel, "");
    }

    char displayBuf[16];
    if (strlen(tempBuf) > 0) {
        snprintf(displayBuf, sizeof(displayBuf), "%s°C", tempBuf);
    } else {
        snprintf(displayBuf, sizeof(displayBuf), "--°C");
    }
    lv_label_set_text(tempLabel, displayBuf);

    if (strlen(condBuf) > 0) {
        lv_label_set_text(condLabel, _condToSymbol(condBuf));
    } else {
        lv_label_set_text(condLabel, "暂无数据");
    }

    hintLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(hintLabel, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(hintLabel, &noto_cjk_l1_14px, 0);
    lv_label_set_text(hintLabel, "7/7 天气");
    lv_obj_align(hintLabel, LV_ALIGN_BOTTOM_MID, 0, -5);
}

void PageWeather::destroy() {
    titleLabel = nullptr;
    locLabel = nullptr;
    tempLabel = nullptr;
    condLabel = nullptr;
    hintLabel = nullptr;
}

void PageWeather::update() {
    static char lastTemp[16] = "";
    static char lastCond[32] = "";
    static char lastLoc[32] = "";

    if (!tempLabel || !condLabel) return;

    char tempBuf[16];
    char condBuf[32];
    char locBuf[32];
    webContent.getWeather(tempBuf, sizeof(tempBuf), condBuf, sizeof(condBuf), locBuf, sizeof(locBuf));

    if (strcmp(locBuf, lastLoc) != 0) {
        lv_label_set_text(locLabel, locBuf);
        strncpy(lastLoc, locBuf, sizeof(lastLoc) - 1);
        lastLoc[sizeof(lastLoc) - 1] = '\0';
    }

    if (strcmp(tempBuf, lastTemp) != 0) {
        char displayBuf[16];
        if (strlen(tempBuf) > 0) {
            snprintf(displayBuf, sizeof(displayBuf), "%s°C", tempBuf);
        } else {
            snprintf(displayBuf, sizeof(displayBuf), "--°C");
        }
        lv_label_set_text(tempLabel, displayBuf);
        strncpy(lastTemp, tempBuf, sizeof(lastTemp) - 1);
        lastTemp[sizeof(lastTemp) - 1] = '\0';
    }

    if (strcmp(condBuf, lastCond) != 0) {
        if (strlen(condBuf) > 0) {
            lv_label_set_text(condLabel, _condToSymbol(condBuf));
        } else {
            lv_label_set_text(condLabel, "暂无数据");
        }
        strncpy(lastCond, condBuf, sizeof(lastCond) - 1);
        lastCond[sizeof(lastCond) - 1] = '\0';
    }
}