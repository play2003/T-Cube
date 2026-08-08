#include "page_stickers.h"
#include "../config.h"
#include "../display.h"
#include "../font_cn.h"
#include "../gamepad.h"
#include "sticker_assets.h"
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <cstdio>
#include <cstring>

#define TRANSPARENT 0x0001
#define STICKER_AUTO_CYCLE_MS 4000

static TFT_eSprite *stickerSprite = nullptr;
static lv_timer_t *stickerTimer = nullptr;
static lv_obj_t *categoryLabel = nullptr;
static lv_obj_t *nameLabel = nullptr;
static lv_obj_t *indexLabel = nullptr;
static lv_obj_t *hintLabel = nullptr;

static int currentSticker = 0;
static int currentFrame = 0;
static unsigned long lastFrameTime = 0;
static unsigned long stickerStartTime = 0;
static float bounceOffset = 0.0f;

static void pushImageTransparent(int dx, int dy, int w, int h, const uint16_t *src) {
    uint16_t *buf = (uint16_t *)stickerSprite->getPointer();
    int bufW = TFT_HOR_RES;
    for (int y = 0; y < h; y++) {
        int dy2 = dy + y;
        if (dy2 < 0 || dy2 >= TFT_VER_RES) continue;
        const uint16_t *srcRow = src + y * w;
        uint16_t *dstRow = buf + dy2 * bufW;
        for (int x = 0; x < w; x++) {
            int dx2 = dx + x;
            if (dx2 < 0 || dx2 >= bufW) continue;
            uint16_t px = srcRow[x];
            if (px != TRANSPARENT) {
                px = (px >> 8) | (px << 8);
                dstRow[dx2] = px;
            }
        }
    }
}

static void drawCurrentSticker() {
    const StickerDef &s = stickers[currentSticker];

    stickerSprite->fillSprite(TFT_BLACK);

    int imgW = s.width;
    int imgH = s.height;
    int dx = (TFT_HOR_RES - imgW) / 2;
    int dy = (TFT_VER_RES - imgH) / 2 - 5 + (int)bounceOffset;

    pushImageTransparent(dx, dy, imgW, imgH, s.frames[currentFrame]);

    stickerSprite->pushSprite(0, 0);
}

static void updateLabels() {
    const StickerDef &s = stickers[currentSticker];
    lv_label_set_text(categoryLabel, s.category);
    lv_label_set_text(nameLabel, s.name);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d/%d", currentSticker + 1, STICKER_COUNT);
    lv_label_set_text(indexLabel, buf);
}

static void stickerTimerCb(lv_timer_t *t) {
    unsigned long now = millis();
    const StickerDef &s = stickers[currentSticker];

    int frameDelay = s.delays[currentFrame];
    if (now - lastFrameTime >= (unsigned long)frameDelay) {
        currentFrame = (currentFrame + 1) % s.frameCount;
        lastFrameTime = now;
    }

    float cycleT = (now - stickerStartTime) / (float)STICKER_AUTO_CYCLE_MS;
    if (cycleT > 1.0f) cycleT = 1.0f;
    bounceOffset = sinf(cycleT * PI * 2) * 2.0f;

    if (now - stickerStartTime >= STICKER_AUTO_CYCLE_MS) {
        currentSticker = (currentSticker + 1) % STICKER_COUNT;
        currentFrame = 0;
        stickerStartTime = now;
        lastFrameTime = now;
        updateLabels();
    }

    drawCurrentSticker();
}

void PageStickers::create() {
    currentSticker = 0;
    currentFrame = 0;
    stickerStartTime = millis();
    lastFrameTime = millis();
    bounceOffset = 0;

    stickerSprite = new TFT_eSprite(&display.tft());
    stickerSprite->createSprite(TFT_HOR_RES, TFT_VER_RES);
    stickerSprite->fillSprite(TFT_BLACK);
    stickerSprite->setSwapBytes(true);

    categoryLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(categoryLabel, lv_color_hex(0x64B4FF), 0);
    lv_obj_set_style_text_font(categoryLabel, &noto_cjk_l1_14px, 0);
    lv_obj_align(categoryLabel, LV_ALIGN_TOP_MID, 0, 6);

    nameLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(nameLabel, lv_color_white(), 0);
    lv_obj_set_style_text_font(nameLabel, &noto_cjk_l1_20px, 0);
    lv_obj_align(nameLabel, LV_ALIGN_BOTTOM_MID, 0, -28);

    indexLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(indexLabel, lv_color_hex(0x888888), 0);
    lv_obj_set_style_text_font(indexLabel, &noto_cjk_l1_14px, 0);
    lv_obj_align(indexLabel, LV_ALIGN_BOTTOM_MID, 0, -10);

    hintLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(hintLabel, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(hintLabel, &noto_cjk_l1_14px, 0);
    lv_label_set_text(hintLabel, "4/7 贴纸");
    lv_obj_align(hintLabel, LV_ALIGN_BOTTOM_RIGHT, -5, -5);

    updateLabels();

    stickerTimer = lv_timer_create(stickerTimerCb, 33, nullptr);
}

void PageStickers::destroy() {
    if (stickerTimer) {
        lv_timer_del(stickerTimer);
        stickerTimer = nullptr;
    }
    if (stickerSprite) {
        stickerSprite->deleteSprite();
        delete stickerSprite;
        stickerSprite = nullptr;
    }
    categoryLabel = nullptr;
    nameLabel = nullptr;
    indexLabel = nullptr;
    hintLabel = nullptr;
}

void PageStickers::update() {
}

bool PageStickers::onGamepad(uint8_t btn) {
    if (btn == GP_A) {
        nextSticker();
        return true;
    }
    return false;
}

void PageStickers::nextSticker() {
    currentSticker = (currentSticker + 1) % STICKER_COUNT;
    currentFrame = 0;
    stickerStartTime = millis();
    lastFrameTime = millis();
    updateLabels();
}
