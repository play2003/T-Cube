#include "page_message.h"
#include "../config.h"
#include "../web_content.h"
#include "../font_cn.h"
#include "../scroll_helper.h"
#include <lvgl.h>
#include <cstdio>
#include <cstring>

static lv_obj_t *titleLabel = nullptr;
static lv_obj_t *hintLabel = nullptr;
static lv_obj_t *scrollContainer = nullptr;

void PageMessage::create() {
    titleLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(titleLabel, lv_color_hex(0xBA68C8), 0);
    lv_obj_set_style_text_font(titleLabel, &noto_cjk_l1_20px, 0);
    lv_label_set_text(titleLabel, "留言");
    lv_obj_align(titleLabel, LV_ALIGN_TOP_MID, 0, 5);

    scrollContainer = lv_obj_create(lv_scr_act());
    lv_obj_set_size(scrollContainer, TFT_HOR_RES, TFT_VER_RES - 55);
    lv_obj_align(scrollContainer, LV_ALIGN_TOP_LEFT, 0, 30);
    lv_obj_set_style_bg_opa(scrollContainer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(scrollContainer, 0, 0);
    lv_obj_set_style_pad_all(scrollContainer, 0, 0);
    lv_obj_add_flag(scrollContainer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(scrollContainer, LV_SCROLLBAR_MODE_OFF);

    int count = webContent.getMessageCount();
    if (count > 20) count = 20;

    if (count == 0) {
        lv_obj_t *emptyLabel = lv_label_create(scrollContainer);
        lv_obj_set_style_text_color(emptyLabel, lv_color_hex(0xFFD54F), 0);
        lv_obj_set_style_text_font(emptyLabel, &noto_cjk_l1_20px, 0);
        lv_label_set_text(emptyLabel, "暂无留言\n\n前往 Web 管理页面添加");
        lv_obj_align(emptyLabel, LV_ALIGN_TOP_LEFT, 10, 5);
    } else {
        int yPos = 0;
        for (int i = 0; i < count; i++) {
            char sender[64], content[256];
            webContent.getMessageParts(i, sender, sizeof(sender), content, sizeof(content));
            if (strlen(sender) == 0 && strlen(content) == 0) continue;

            lv_obj_t *senderLabel = lv_label_create(scrollContainer);
            lv_obj_set_style_text_color(senderLabel, lv_color_hex(0xFF6B9D), 0);
            lv_obj_set_style_text_font(senderLabel, &noto_cjk_l1_20px, 0);
            lv_label_set_text(senderLabel, sender);
            lv_obj_align(senderLabel, LV_ALIGN_TOP_LEFT, 10, yPos);
            yPos += 28;

            lv_obj_t *contentLabel = lv_label_create(scrollContainer);
            lv_obj_set_style_text_color(contentLabel, lv_color_hex(0x80DEEA), 0);
            lv_obj_set_style_text_font(contentLabel, &noto_cjk_l1_20px, 0);
            lv_obj_set_width(contentLabel, TFT_HOR_RES - 20);
            lv_label_set_long_mode(contentLabel, LV_LABEL_LONG_WRAP);
            lv_label_set_text(contentLabel, content);
            lv_obj_align(contentLabel, LV_ALIGN_TOP_LEFT, 10, yPos);
            yPos += 28 + 10;
        }
    }

    scrollHelper.init(scrollContainer);

    hintLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(hintLabel, lv_color_hex(0xBA68C8), 0);
    lv_obj_set_style_text_font(hintLabel, &noto_cjk_l1_14px, 0);
    lv_label_set_text(hintLabel, "5/7 留言");
    lv_obj_align(hintLabel, LV_ALIGN_BOTTOM_MID, 0, -5);
}

void PageMessage::destroy() {
    scrollHelper.reset();
    titleLabel = nullptr;
    hintLabel = nullptr;
    scrollContainer = nullptr;
}

void PageMessage::update() {
}