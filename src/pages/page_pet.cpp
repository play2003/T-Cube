#include "page_pet.h"
#include "../config.h"
#include "../web_content.h"
#include "../font_cn.h"
#include "../display.h"
#include "../gamepad.h"
#include "../page_manager.h"
#include "../pet_stats.h"
#include "../time_manager.h"
#include "../egg_heart_asset.h"
#include "../logger.h"
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <cstdio>
#include <cstring>
#include <math.h>

// === Normal page widgets ===
static lv_obj_t *titleLabel = nullptr;
static lv_obj_t *nameLabel = nullptr;
static lv_obj_t *emojiLabel = nullptr;
static lv_obj_t *photo = nullptr;
static lv_obj_t *hintLabel = nullptr;

// === Animation state ===
#define TRANSPARENT 0x0001
#define MENU_BAR_H 24
#define HINT_BAR_H 16
#define EGG_W EGG_MEDIUM_W
#define EGG_H EGG_MEDIUM_H

static TFT_eSprite *animSprite = nullptr;
static lv_timer_t *animTimer = nullptr;
static bool animActive = false;

enum AnimPhase { AP_BOUNCE, AP_WOBBLE, AP_CRACK, AP_HATCH, AP_DONE };
static AnimPhase animPhase = AP_BOUNCE;
static unsigned long phaseStart = 0;

static float eggY, vy;
static int bounceCount = 0;
static int crackLevel = 0;
static unsigned long lastCrack = 0;

// Egg size based on day
static float eggScale = 1.0f;
static int eggDrawW = EGG_W;
static int eggDrawH = EGG_H;

#define GROUND_Y (TFT_VER_RES - 25)
#define GRAVITY 0.28f
#define BOUNCE_FORCE 0.6f

#define EGG_BDAY_KEY "egg_bday"

// Pet sub-state machine
enum PetMode { PET_IDLE, PET_MENU, PET_STATS, PET_GAME_MATH, PET_GAME_RESULT };
static PetMode petMode = PET_IDLE;
static void particleCleanup();

// Menu state
static const char *menuLabels[] = {"Stats", "Feed", "Learn", "Rest"};
static const int MENU_COUNT = 4;
static int menuSel = 0;

// Day 1=small(0.7), Day 2=medium(1.0), Day 3+=large(1.3)
static void initEggScale() {
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE_INFO, true);
    int64_t birthday = prefs.getLong64(EGG_BDAY_KEY, 0);
    prefs.end();

    if (birthday == 0) {
        birthday = time(NULL);
        if (birthday <= 0) birthday = 1;
        prefs.begin(NVS_NAMESPACE_INFO, false);
        prefs.putLong64(EGG_BDAY_KEY, birthday);
        prefs.end();
    }

    int64_t now = time(NULL);
    int64_t daysElapsed = (now - birthday) / 86400;

    if (daysElapsed < 1)
        eggScale = 0.7f;
    else if (daysElapsed < 2)
        eggScale = 1.0f;
    else
        eggScale = 1.3f;

    eggDrawW = (int)(EGG_W * eggScale);
    eggDrawH = (int)(EGG_H * eggScale);
}

// Nearest-neighbor scaled blit with transparency
static void pushImageScaled(int dx, int dy, const uint16_t *src,
                             int srcW, int srcH, float scale) {
    if (scale <= 0.01f) return;
    int dstW = (int)(srcW * scale);
    int dstH = (int)(srcH * scale);
    uint16_t *buf = (uint16_t *)animSprite->getPointer();
    int bufW = TFT_HOR_RES;

    for (int y = 0; y < dstH; y++) {
        int sy = (int)(y / scale);
        if (sy >= srcH) sy = srcH - 1;
        int dy2 = dy + y;
        if (dy2 < 0 || dy2 >= TFT_VER_RES) continue;
        const uint16_t *srcRow = src + sy * srcW;
        uint16_t *dstRow = buf + dy2 * bufW;
        for (int x = 0; x < dstW; x++) {
            int sx = (int)(x / scale);
            if (sx >= srcW) sx = srcW - 1;
            int dx2 = dx + x;
            if (dx2 < 0 || dx2 >= bufW) continue;
            uint16_t px = srcRow[sx];
            if (px != TRANSPARENT) {
                px = (px >> 8) | (px << 8);
                dstRow[dx2] = px;
            }
        }
    }
}

// Draw egg at position, bottom-aligned, with optional horizontal offset
static void drawEggScaled(float cx, float bottomY, float offsetX) {
    int dx = (int)(cx - eggDrawW / 2.0f + offsetX);
    int dy = (int)(bottomY - eggDrawH);
    if (eggScale > 0.99f && eggScale < 1.01f) {
        animSprite->pushImage(dx, dy, EGG_W, EGG_H, egg_medium_idle);
    } else {
        pushImageScaled(dx, dy, egg_medium_idle, EGG_W, EGG_H, eggScale);
    }
}

static void createPetContent() {
    char name[64], emoji[16], photoPath[64];
    webContent.getPet(name, sizeof(name), emoji, sizeof(emoji), photoPath, sizeof(photoPath));
    bool hasData = strlen(photoPath) > 0 || strlen(emoji) > 0 || strlen(name) > 0;

    if (!hasData) {
        lv_obj_t *emptyLabel = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(emptyLabel, lv_color_hex(0x888888), 0);
        lv_obj_set_style_text_font(emptyLabel, &noto_cjk_l1_14px, 0);
        lv_label_set_text(emptyLabel, "暂无宠物信息\n前往 Web 管理页面添加");
        lv_obj_center(emptyLabel);
    } else {
        titleLabel = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(titleLabel, lv_color_white(), 0);
        lv_obj_set_style_text_font(titleLabel, &noto_cjk_l1_20px, 0);
        lv_label_set_text(titleLabel, "我的宠物");
        lv_obj_align(titleLabel, LV_ALIGN_TOP_MID, 0, 5);

        if (strlen(photoPath) > 0) {
            photo = lv_img_create(lv_scr_act());
            lv_img_set_src(photo, photoPath);
            lv_obj_align(photo, LV_ALIGN_CENTER, 0, -15);
        }
        if (strlen(emoji) > 0) {
            emojiLabel = lv_label_create(lv_scr_act());
            lv_obj_set_style_text_color(emojiLabel, lv_color_white(), 0);
            lv_obj_set_style_text_font(emojiLabel, &lv_font_montserrat_48, 0);
            lv_label_set_text(emojiLabel, emoji);
            if (photo)
                lv_obj_align_to(emojiLabel, photo, LV_ALIGN_OUT_TOP_MID, 0, -5);
            else
                lv_obj_align(emojiLabel, LV_ALIGN_CENTER, 0, -15);
        }
        if (strlen(name) > 0) {
            nameLabel = lv_label_create(lv_scr_act());
            lv_obj_set_style_text_color(nameLabel, lv_color_white(), 0);
            lv_obj_set_style_text_font(nameLabel, &noto_cjk_l1_20px, 0);
            lv_label_set_text(nameLabel, name);
            lv_label_set_long_mode(nameLabel, LV_LABEL_LONG_SCROLL_CIRCULAR);
            lv_obj_set_width(nameLabel, TFT_HOR_RES - 20);
            if (emojiLabel)
                lv_obj_align_to(nameLabel, emojiLabel, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
            else if (photo)
                lv_obj_align_to(nameLabel, photo, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
            else
                lv_obj_align(nameLabel, LV_ALIGN_CENTER, 0, 0);
        }
    }

    hintLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(hintLabel, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(hintLabel, &noto_cjk_l1_14px, 0);
    lv_label_set_text(hintLabel, "3/7 宠物");
    lv_obj_align(hintLabel, LV_ALIGN_BOTTOM_MID, 0, -5);
}

static void animTimerCb(lv_timer_t *t) {
    if (!animActive || !animSprite) return;

    unsigned long now = millis();
    unsigned long phaseElapsed = now - phaseStart;

    float cx = TFT_HOR_RES / 2.0f;
    float eggGroundY = GROUND_Y - eggDrawH / 2.0f;
    float heightAbove = eggGroundY - eggY;
    if (heightAbove < 0) heightAbove = 0;

    animSprite->fillSprite(TFT_BLACK);

    if (petMode == PET_MENU) {
        animSprite->fillRect(0, 0, TFT_HOR_RES, MENU_BAR_H, 0x1085);
        animSprite->drawFastHLine(0, MENU_BAR_H, TFT_HOR_RES, 0x4A50);
        animSprite->setTextFont(2);
        animSprite->setTextSize(1);
        char iqBuf[16];
        snprintf(iqBuf, sizeof(iqBuf), "IQ:%d", petStats.get().iq);
        animSprite->setTextColor(0x07FF, 0x1085);
        animSprite->setCursor(4, 4);
        animSprite->print(iqBuf);
        for (int i = 0; i < MENU_COUNT; i++) {
            int x = 60 + i * 62;
            bool sel = (i == menuSel);
            animSprite->setTextColor(sel ? 0xFFE0 : 0x8C71, 0x1085);
            animSprite->setCursor(x, 4);
            animSprite->print(menuLabels[i]);
            if (sel) animSprite->drawFastHLine(x, MENU_BAR_H - 2, 40, 0xFFE0);
        }
        animSprite->setTextFont(1);
        animSprite->setTextColor(0x7BEF, TFT_BLACK);
        animSprite->setCursor(50, TFT_VER_RES - HINT_BAR_H + 3);
        animSprite->print("L/R:Select  A:OK  B:Back");
    }

    // Shadow scales with egg size and bounce height
    float sScale = 1.0f - (heightAbove / 80.0f) * 0.4f;
    if (sScale < 0.5f) sScale = 0.5f;
    int sw = (int)(eggDrawW * sScale);
    int sh = (int)(eggDrawW * 0.22f * sScale);
    if (sw < 10) sw = 10;
    if (sh < 4) sh = 4;
    animSprite->fillEllipse((int)cx, GROUND_Y + 3, sw / 2, sh / 2, 0x4208);

    switch (animPhase) {
        case AP_BOUNCE: {
            vy += GRAVITY;
            eggY += vy;
            if (eggY >= eggGroundY) {
                eggY = eggGroundY;
                vy = -vy * BOUNCE_FORCE;
                bounceCount++;
                if (bounceCount >= 2 || fabsf(vy) < 1.5f) {
                    animPhase = AP_WOBBLE;
                    phaseStart = now;
                }
            }
            drawEggScaled(cx, eggY + eggDrawH / 2.0f, 0);
            break;
        }
        case AP_WOBBLE: {
            float t = phaseElapsed / 1000.0f;
            float kickInterval = 1.1f;
            int kickNum = (int)(t / kickInterval);
            float kickT = t - kickNum * kickInterval;

            float damping = 2.8f;
            float freq = 4.5f;
            float amplitude = (5.0f + kickNum * 3.0f) * eggScale;

            float envelope = expf(-damping * kickT);
            float oscillation = sinf(2.0f * PI * freq * kickT);
            float offsetX = amplitude * envelope * oscillation;
            float offsetY = fabsf(offsetX) * 0.25f;

            drawEggScaled(cx, GROUND_Y + offsetY, offsetX);

            if (kickNum >= 3) {
                animPhase = AP_BOUNCE;
                phaseStart = now;
                eggY = 30;
                vy = 0;
                bounceCount = 0;
            }
            break;
        }
    }

    animSprite->pushSprite(0, 0);
}

// ============================================================
// Sub-state machine: IDLE / MENU / STATS / GAME_MATH / RESULT
// ============================================================

static void enterIdle();
static void enterMenu();
static void enterStats();
static void enterMathGame();
static void enterResult(int score, int total);

void PagePet::create() {
    initEggScale();
    petStats.init();
    enterIdle();
}

void PagePet::destroy() {
    if (animTimer) {
        lv_timer_del(animTimer);
        animTimer = nullptr;
    }
    if (animSprite) {
        animSprite->deleteSprite();
        delete animSprite;
        animSprite = nullptr;
    }
    animActive = false;
    petMode = PET_IDLE;
    titleLabel = nullptr;
    nameLabel = nullptr;
    emojiLabel = nullptr;
    photo = nullptr;
    hintLabel = nullptr;
}

void PagePet::update() {
}

// ============================================================
// Sub-state machine: IDLE / MENU / STATS / GAME_MATH
// ============================================================

// --- IDLE ---

static void enterIdle() {
    petMode = PET_IDLE;
    pageManager.setAutoRotate(true);
    animActive = true;
    animPhase = AP_BOUNCE;
    phaseStart = millis();
    eggY = 30;
    vy = 0;
    bounceCount = 0;
    if (!animSprite) {
        animSprite = new TFT_eSprite(&display.tft());
        animSprite->createSprite(TFT_HOR_RES, TFT_VER_RES);
        animSprite->fillSprite(TFT_BLACK);
        animSprite->setSwapBytes(true);
    }
    if (!animTimer) {
        animTimer = lv_timer_create(animTimerCb, 33, nullptr);
    }
}

static void exitIdle() {
    if (animTimer) {
        lv_timer_del(animTimer);
        animTimer = nullptr;
    }
    animActive = false;
    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
}

// --- MENU ---

static void enterMenu() {
    petMode = PET_MENU;
    pageManager.setAutoRotate(false);
    particleCleanup();
    menuSel = 0;

    if (!animTimer) {
        animActive = true;
        animPhase = AP_BOUNCE;
        phaseStart = millis();
        eggY = 30;
        vy = 0;
        bounceCount = 0;
        if (!animSprite) {
            animSprite = new TFT_eSprite(&display.tft());
            animSprite->createSprite(TFT_HOR_RES, TFT_VER_RES);
            animSprite->fillSprite(TFT_BLACK);
            animSprite->setSwapBytes(true);
        }
        animTimer = lv_timer_create(animTimerCb, 33, nullptr);
    }
}

static bool handleMenu(uint8_t btn) {
    switch (btn) {
        case GP_LEFT:
            menuSel = (menuSel - 1 + MENU_COUNT) % MENU_COUNT;
            return true;
        case GP_RIGHT:
            menuSel = (menuSel + 1) % MENU_COUNT;
            return true;
        case GP_A:
            switch (menuSel) {
                case 0: exitIdle(); enterStats(); return true;
                case 1: petStats.feed(15); return true;
                case 2: exitIdle(); enterMathGame(); return true;
                case 3: petStats.rest(10); return true;
            }
            return true;
        case GP_B:
            enterIdle();
            return true;
        default:
            return false;
    }
}

// --- STATS ---

static lv_obj_t *statTitle = nullptr;
static lv_obj_t *statBars[4] = {};
static lv_obj_t *statLabels[4] = {};
static lv_obj_t *statHint = nullptr;
static const char *statNames[] = {"Hunger", "Happy", "IQ", "Health"};
static const uint32_t statColors[] = {0xFFD54F, 0xFF6B9D, 0x80DEEA, 0x69F0AE};

static void enterStats() {
    petMode = PET_STATS;
    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    statTitle = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(statTitle, lv_color_hex(0xFF6B9D), 0);
    lv_obj_set_style_text_font(statTitle, &noto_cjk_l1_20px, 0);
    lv_label_set_text(statTitle, "Egg Stats");
    lv_obj_align(statTitle, LV_ALIGN_TOP_MID, 0, 5);

    PetStats s = petStats.get();
    uint8_t vals[] = {s.hunger, s.happy, s.iq, s.health};

    for (int i = 0; i < 4; i++) {
        statLabels[i] = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(statLabels[i], lv_color_hex(statColors[i]), 0);
        lv_obj_set_style_text_font(statLabels[i], &noto_cjk_l1_14px, 0);
        char buf[24];
        snprintf(buf, sizeof(buf), "%-7s %3d", statNames[i], vals[i]);
        lv_label_set_text(statLabels[i], buf);
        lv_obj_align(statLabels[i], LV_ALIGN_TOP_LEFT, 20, 35 + i * 26);

        statBars[i] = lv_bar_create(lv_scr_act());
        lv_obj_set_size(statBars[i], 120, 10);
        lv_obj_set_style_bg_color(statBars[i], lv_color_hex(0x333333), 0);
        lv_obj_set_style_bg_color(statBars[i], lv_color_hex(statColors[i]), LV_PART_INDICATOR);
        lv_bar_set_range(statBars[i], 0, 100);
        lv_bar_set_value(statBars[i], vals[i], LV_ANIM_OFF);
        lv_obj_align_to(statBars[i], statLabels[i], LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    }

    statHint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(statHint, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(statHint, &noto_cjk_l1_14px, 0);
    lv_label_set_text(statHint, "B: Back");
    lv_obj_align(statHint, LV_ALIGN_BOTTOM_MID, 0, -5);
}

static bool handleStats(uint8_t btn) {
    if (btn == GP_B) {
        enterMenu();
        return true;
    }
    return false;
}

// --- MATH GAME ---

#define MATH_TOTAL 10
static int mathQ;
static int mathScore;
static int mathA, mathB, mathAns;
static char mathOpChar;
static int mathChoices[4];
static lv_obj_t *mathTitle = nullptr;
static lv_obj_t *mathQuestion = nullptr;
static lv_obj_t *mathChoicesLbl[4] = {};
static lv_obj_t *mathHint = nullptr;
static lv_obj_t *mathFeedback = nullptr;
static unsigned long feedbackUntil = 0;

// --- Particle system ---
#define MAX_PARTICLES 16
struct Particle {
    lv_obj_t *obj;
    float x, y, vx, vy;
    int life;
    bool active;
};
static Particle particles[MAX_PARTICLES];
static lv_timer_t *particleTimer = nullptr;

static void particleTimerCb(lv_timer_t *t) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!particles[i].active) continue;
        particles[i].vy += 0.25f;
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].life--;
        lv_obj_set_pos(particles[i].obj, (int)particles[i].x, (int)particles[i].y);
        lv_opa_t opa = (particles[i].life > 20) ? LV_OPA_COVER : (lv_opa_t)(particles[i].life * 12);
        lv_obj_set_style_opa(particles[i].obj, opa, 0);
        if (particles[i].life <= 0 || particles[i].y > TFT_VER_RES + 10) {
            if (lv_obj_is_valid(particles[i].obj)) lv_obj_del(particles[i].obj);
            particles[i].obj = nullptr;
            particles[i].active = false;
        }
    }
}

static void particleBurst(int cx, int cy, int count) {
    static const uint32_t colors[] = {0xFF6B9D, 0xFFD54F, 0x80DEEA, 0xBA68C8, 0x69F0AE};
    for (int i = 0; i < count; i++) {
        int slot = -1;
        for (int j = 0; j < MAX_PARTICLES; j++) {
            if (!particles[j].active) { slot = j; break; }
        }
        if (slot < 0) break;

        particles[slot].obj = lv_obj_create(lv_scr_act());
        int size = 4 + random(5);
        lv_obj_set_size(particles[slot].obj, size, size);
        lv_obj_set_style_bg_color(particles[slot].obj, lv_color_hex(colors[random(5)]), 0);
        lv_obj_set_style_border_width(particles[slot].obj, 0, 0);
        lv_obj_set_style_radius(particles[slot].obj, size / 2, 0);
        lv_obj_clear_flag(particles[slot].obj, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_opa(particles[slot].obj, LV_OPA_COVER, 0);

        particles[slot].x = cx;
        particles[slot].y = cy;
        float angle = random(0, 360) * PI / 180.0f;
        float speed = random(3, 8);
        particles[slot].vx = cosf(angle) * speed;
        particles[slot].vy = sinf(angle) * speed - 4.0f;
        particles[slot].life = 30 + random(15);
        particles[slot].active = true;
        lv_obj_set_pos(particles[slot].obj, cx, cy);
    }
}

static void particleCleanup() {
    if (particleTimer) {
        lv_timer_del(particleTimer);
        particleTimer = nullptr;
    }
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active && particles[i].obj) {
            if (lv_obj_is_valid(particles[i].obj)) lv_obj_del(particles[i].obj);
            particles[i].obj = nullptr;
            particles[i].active = false;
        }
    }
}

static const char *choiceBtns[] = {"A", "B", "X", "Y"};
static const uint32_t choiceColors[] = {0xFF6B9D, 0xBA68C8, 0xFFD54F, 0x80DEEA};

static void mathGenQuestion() {
    if (random(2) == 0) {
        mathA = random(1, 21);
        mathB = random(1, 31 - mathA);
        mathAns = mathA + mathB;
        mathOpChar = '+';
    } else {
        mathA = random(2, 31);
        mathB = random(1, mathA);
        mathAns = mathA - mathB;
        mathOpChar = '-';
    }

    int correctSlot = random(4);
    for (int i = 0; i < 4; i++) {
        if (i == correctSlot) {
            mathChoices[i] = mathAns;
        } else {
            int v;
            bool dup;
            do {
                int delta = random(1, 6) * (random(2) ? 1 : -1);
                v = mathAns + delta;
                if (v < 0) v = abs(delta);
                dup = (v == mathAns);
                for (int j = 0; j < i && !dup; j++) {
                    if (mathChoices[j] == v) dup = true;
                }
            } while (dup);
            mathChoices[i] = v;
        }
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "%d %c %d = ?", mathA, mathOpChar, mathB);
    lv_label_set_text(mathQuestion, buf);
    lv_label_set_text(mathFeedback, "");
}

static int mathSel = 0;

static void mathRefreshChoices() {
    for (int i = 0; i < 4; i++) {
        char cbuf[16];
        snprintf(cbuf, sizeof(cbuf), "%s %d", i == mathSel ? ">" : " ", mathChoices[i]);
        lv_label_set_text(mathChoicesLbl[i], cbuf);
        lv_obj_set_style_text_color(mathChoicesLbl[i],
            i == mathSel ? lv_color_hex(choiceColors[i]) : lv_color_hex(0x888888), 0);
    }
}

static void enterMathGame() {
    petMode = PET_GAME_MATH;
    mathQ = 0;
    mathScore = 0;
    mathSel = 0;
    feedbackUntil = 0;
    memset(particles, 0, sizeof(particles));
    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    particleTimer = lv_timer_create(particleTimerCb, 33, nullptr);

    mathTitle = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(mathTitle, lv_color_hex(0xFF6B9D), 0);
    lv_obj_set_style_text_font(mathTitle, &noto_cjk_l1_14px, 0);
    lv_obj_align(mathTitle, LV_ALIGN_TOP_LEFT, 10, 5);

    mathQuestion = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(mathQuestion, lv_color_white(), 0);
    lv_obj_set_style_text_font(mathQuestion, &lv_font_montserrat_48, 0);
    lv_obj_align(mathQuestion, LV_ALIGN_TOP_MID, 0, 28);

    for (int i = 0; i < 4; i++) {
        mathChoicesLbl[i] = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_font(mathChoicesLbl[i], &noto_cjk_l1_20px, 0);
        int col = i % 2;
        int row = i / 2;
        lv_obj_align(mathChoicesLbl[i], LV_ALIGN_TOP_LEFT, 55 + col * 130, 95 + row * 28);
    }

    mathFeedback = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(mathFeedback, &noto_cjk_l1_20px, 0);
    lv_obj_align(mathFeedback, LV_ALIGN_CENTER, 0, 65);

    mathHint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(mathHint, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(mathHint, &noto_cjk_l1_14px, 0);
    lv_label_set_text(mathHint, "D-Pad: Select  A: OK  B: Quit");
    lv_obj_align(mathHint, LV_ALIGN_BOTTOM_MID, 0, -5);

    mathGenQuestion();
    mathRefreshChoices();
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "Smart Egg  IQ:%d  Q:%d/%d", petStats.get().iq, mathQ + 1, MATH_TOTAL);
    lv_label_set_text(mathTitle, tbuf);
}

static bool handleMath(uint8_t btn) {
    if (feedbackUntil > 0 && millis() < feedbackUntil) return true;
    if (feedbackUntil > 0 && millis() >= feedbackUntil) {
        feedbackUntil = 0;
        mathQ++;
        if (mathQ >= MATH_TOTAL) {
            enterResult(mathScore, MATH_TOTAL);
            return true;
        }
        mathGenQuestion();
        mathSel = 0;
        mathRefreshChoices();
        char tbuf[32];
        snprintf(tbuf, sizeof(tbuf), "Smart Egg  IQ:%d  Q:%d/%d", petStats.get().iq, mathQ + 1, MATH_TOTAL);
        lv_label_set_text(mathTitle, tbuf);
        return true;
    }

    if (btn == GP_B) {
        enterMenu();
        return true;
    }

    switch (btn) {
        case GP_UP:    mathSel = (mathSel < 2) ? mathSel : mathSel - 2; break;
        case GP_DOWN:  mathSel = (mathSel < 2) ? mathSel + 2 : mathSel; break;
        case GP_LEFT:  mathSel = (mathSel % 2 == 0) ? mathSel : mathSel - 1; break;
        case GP_RIGHT: mathSel = (mathSel % 2 == 1) ? mathSel : mathSel + 1; break;
        case GP_A:
            if (mathChoices[mathSel] == mathAns) {
                mathScore++;
                lv_obj_set_style_text_color(mathFeedback, lv_color_hex(0x69F0AE), 0);
                char buf[16];
                snprintf(buf, sizeof(buf), "Correct! %d/%d", mathScore, mathQ + 1);
                lv_label_set_text(mathFeedback, buf);
                int pCount = 6 + mathScore * 2;
                if (pCount > MAX_PARTICLES) pCount = MAX_PARTICLES;
                particleBurst(TFT_HOR_RES / 2, 55, pCount);
            } else {
                lv_obj_set_style_text_color(mathFeedback, lv_color_hex(0xF85149), 0);
                char buf[24];
                snprintf(buf, sizeof(buf), "Answer: %d", mathAns);
                lv_label_set_text(mathFeedback, buf);
            }
            feedbackUntil = millis() + 1200;
            return true;
        default:
            return false;
    }
    mathRefreshChoices();
    return true;
}

// --- RESULT ---

static lv_obj_t *resultTitle = nullptr;
static lv_obj_t *resultScore = nullptr;
static lv_obj_t *resultHint = nullptr;

static void enterResult(int score, int total) {
    petMode = PET_GAME_RESULT;
    particleCleanup();
    int iqGain = score * 2;
    if (iqGain > 0) petStats.learn(iqGain);

    lv_obj_clean(lv_scr_act());
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    resultTitle = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(resultTitle, &noto_cjk_l1_20px, 0);
    lv_obj_align(resultTitle, LV_ALIGN_TOP_MID, 0, 20);

    resultScore = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(resultScore, &lv_font_montserrat_48, 0);
    lv_obj_align(resultScore, LV_ALIGN_CENTER, 0, -5);

    resultHint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(resultHint, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(resultHint, &noto_cjk_l1_14px, 0);
    lv_label_set_text(resultHint, "A: Menu  B: Back to Egg");
    lv_obj_align(resultHint, LV_ALIGN_BOTTOM_MID, 0, -5);

    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), score >= total * 0.8 ? "Amazing!" : score >= total * 0.5 ? "Good Job!" : "Keep Going!");
    lv_label_set_text(resultTitle, tbuf);
    lv_obj_set_style_text_color(resultTitle,
        score >= total * 0.8 ? lv_color_hex(0x69F0AE) : score >= total * 0.5 ? lv_color_hex(0xFFD54F) : lv_color_hex(0xFF6B9D), 0);

    char sbuf[16];
    snprintf(sbuf, sizeof(sbuf), "%d / %d", score, total);
    lv_obj_set_style_text_color(resultScore, lv_color_white(), 0);
    lv_label_set_text(resultScore, sbuf);

    char iqBuf[32];
    snprintf(iqBuf, sizeof(iqBuf), "IQ +%d  Total IQ: %d", iqGain, petStats.get().iq);
    lv_obj_t *iqLbl = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(iqLbl, lv_color_hex(0x80DEEA), 0);
    lv_obj_set_style_text_font(iqLbl, &noto_cjk_l1_14px, 0);
    lv_label_set_text(iqLbl, iqBuf);
    lv_obj_align(iqLbl, LV_ALIGN_CENTER, 0, 40);

    LOGI("PetGame", "math result: %d/%d, IQ+%d", score, total, iqGain);
}

static bool handleResult(uint8_t btn) {
    if (btn == GP_A) {
        enterMenu();
        return true;
    }
    if (btn == GP_B) {
        enterIdle();
        return true;
    }
    return false;
}

// --- Dispatch ---

bool PagePet::onGamepad(uint8_t btn) {
    switch (petMode) {
        case PET_IDLE: {
            if (btn == GP_A) {
                exitIdle();
                enterMenu();
                return true;
            }
            if (btn == GP_B) {
                animPhase = AP_WOBBLE;
                phaseStart = millis();
                return true;
            }
            if (btn == GP_X) {
                eggY = 20;
                vy = -6;
                animPhase = AP_BOUNCE;
                phaseStart = millis();
                bounceCount = 0;
                return true;
            }
            return false;
        }
        case PET_MENU:
            return handleMenu(btn);
        case PET_STATS:
            return handleStats(btn);
        case PET_GAME_MATH:
            return handleMath(btn);
        case PET_GAME_RESULT:
            return handleResult(btn);
    }
    return false;
}
