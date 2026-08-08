#include "page_schedule.h"
#include "../config.h"
#include "../web_content.h"
#include "../font_cn.h"
#include <lvgl.h>
#include <cstdio>
#include <cstring>

static lv_obj_t *titleLabel = nullptr;
static lv_obj_t *listLabel = nullptr;
static lv_obj_t *hintLabel = nullptr;

void PageSchedule::create() {
    titleLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(titleLabel, lv_color_hex(0xFF6B9D), 0);
    lv_obj_set_style_text_font(titleLabel, &noto_cjk_l1_20px, 0);
    lv_label_set_text(titleLabel, "今日日程");
    lv_obj_align(titleLabel, LV_ALIGN_TOP_MID, 0, 5);

    listLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(listLabel, lv_color_hex(0xFFD54F), 0);
    lv_obj_set_style_text_font(listLabel, &noto_cjk_l1_20px, 0);
    lv_obj_set_size(listLabel, TFT_HOR_RES - 20, TFT_VER_RES - 50);
    lv_obj_align(listLabel, LV_ALIGN_TOP_LEFT, 10, 32);
    lv_label_set_long_mode(listLabel, LV_LABEL_LONG_SCROLL_CIRCULAR);

    char text[512];
    webContent.getSchedule(text, sizeof(text));
    if (strlen(text) == 0) {
        snprintf(text, sizeof(text), "暂无日程\n\n前往 Web 管理页面添加");
    }
    lv_label_set_text(listLabel, text);

    hintLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(hintLabel, lv_color_hex(0xBA68C8), 0);
    lv_obj_set_style_text_font(hintLabel, &noto_cjk_l1_14px, 0);
    lv_label_set_text(hintLabel, "2/7 日程");
    lv_obj_align(hintLabel, LV_ALIGN_BOTTOM_MID, 0, -5);
}

void PageSchedule::destroy() {
    titleLabel = nullptr;
    listLabel = nullptr;
    hintLabel = nullptr;
}

void PageSchedule::update() {
}