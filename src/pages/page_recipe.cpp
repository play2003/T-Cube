#include "page_recipe.h"
#include "../config.h"
#include "../web_content.h"
#include "../font_cn.h"
#include "../scroll_helper.h"
#include <lvgl.h>
#include <cstdio>
#include <cstring>

static lv_obj_t *titleLabel = nullptr;
static lv_obj_t *detailLabel = nullptr;
static lv_obj_t *hintLabel = nullptr;
static lv_obj_t *scrollContainer = nullptr;

void PageRecipe::create() {
    titleLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(titleLabel, lv_color_hex(0xFF8A65), 0);
    lv_obj_set_style_text_font(titleLabel, &noto_cjk_l1_20px, 0);
    lv_obj_align(titleLabel, LV_ALIGN_TOP_MID, 0, 5);

    scrollContainer = lv_obj_create(lv_scr_act());
    lv_obj_set_size(scrollContainer, TFT_HOR_RES, TFT_VER_RES - 55);
    lv_obj_align(scrollContainer, LV_ALIGN_TOP_LEFT, 0, 32);
    lv_obj_set_style_bg_opa(scrollContainer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(scrollContainer, 0, 0);
    lv_obj_set_style_pad_all(scrollContainer, 0, 0);
    lv_obj_add_flag(scrollContainer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(scrollContainer, LV_SCROLLBAR_MODE_OFF);

    detailLabel = lv_label_create(scrollContainer);
    lv_obj_set_style_text_color(detailLabel, lv_color_hex(0xFFD54F), 0);
    lv_obj_set_style_text_font(detailLabel, &noto_cjk_l1_20px, 0);
    lv_obj_set_width(detailLabel, TFT_HOR_RES - 20);
    lv_label_set_long_mode(detailLabel, LV_LABEL_LONG_WRAP);
    lv_obj_align(detailLabel, LV_ALIGN_TOP_LEFT, 10, 0);

    char title[64], detail[512];
    webContent.getRecipe(title, sizeof(title), detail, sizeof(detail));

    if (strlen(title) == 0) {
        lv_label_set_text(titleLabel, "今日食谱");
        lv_label_set_text(detailLabel, "暂无食谱\n\n前往 Web 管理页面添加");
    } else {
        lv_label_set_text(titleLabel, title);
        lv_label_set_text(detailLabel, detail);
    }

    scrollHelper.init(scrollContainer);

    hintLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(hintLabel, lv_color_hex(0xBA68C8), 0);
    lv_obj_set_style_text_font(hintLabel, &noto_cjk_l1_14px, 0);
    lv_label_set_text(hintLabel, "6/7 食谱");
    lv_obj_align(hintLabel, LV_ALIGN_BOTTOM_MID, 0, -5);
}

void PageRecipe::destroy() {
    scrollHelper.reset();
    titleLabel = nullptr;
    detailLabel = nullptr;
    hintLabel = nullptr;
    scrollContainer = nullptr;
}

void PageRecipe::update() {
}