#include "page_nes.h"
#include "../config.h"
#include "../display.h"
#include "../font_cn.h"
#include "../gamepad.h"
#include "../button.h"
#include "../power.h"
#include "../page_manager.h"
#include "../nes_osd.h"
#include "../logger.h"
#include "../wifi_manager.h"
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <FS.h>
#include <SPIFFS.h>

using fs::File;

static const char *TAG = "PageNes";

static lv_obj_t *statusLabel = nullptr;
static char romPath[256];
static bool romFound = false;
static unsigned long noRomTime = 0;
static bool noRomShown = false;

#define MAX_ROMS 32
static char romList[MAX_ROMS][64];
static char romDisplay[MAX_ROMS][64];
static int romCount = 0;
static int selectedIdx = 0;

static void updateRomList() {
    String text;
    for (int i = 0; i < romCount; i++) {
        text += (i == selectedIdx) ? "> " : "  ";
        text += romDisplay[i];
        text += "\n";
    }
    lv_label_set_text(statusLabel, text.c_str());
    lv_obj_align(statusLabel, LV_ALIGN_TOP_LEFT, 10, 10);
}

void PageNes::create() {
    pageManager.setAutoRotate(false);
    romFound = false;
    noRomShown = false;
    statusLabel = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_color(statusLabel, lv_color_white(), 0);
    lv_obj_set_style_text_font(statusLabel, &noto_cjk_l1_20px, 0);
    lv_label_set_text(statusLabel, "NES Loading...");
    lv_obj_align(statusLabel, LV_ALIGN_CENTER, 0, 0);
    lv_timer_handler();

    if (!SPIFFS.begin(true, "/nor")) {
        LOGE(TAG, "SPIFFS mount failed");
        lv_label_set_text(statusLabel, "SPIFFS Error");
        noRomTime = millis();
        noRomShown = true;
        return;
    }

    romCount = 0;
    File root = SPIFFS.open("/");
    File file = root.openNextFile();
    while (file && romCount < MAX_ROMS) {
        const char *name = file.name();
        int len = strlen(name);
        if (len > 4) {
            const char *ext = name + len - 4;
            if (strcasecmp(ext, ".nes") == 0) {
                if (name[0] == '/')
                    snprintf(romList[romCount], sizeof(romList[0]), "/nor%s", name);
                else
                    snprintf(romList[romCount], sizeof(romList[0]), "/nor/%s", name);

                int dstart = (name[0] == '/') ? 1 : 0;
                int dlen = len - 4 - dstart;
                strncpy(romDisplay[romCount], name + dstart, dlen);
                romDisplay[romCount][dlen] = '\0';

                LOGI(TAG, "ROM %d: %s (%s)", romCount, romList[romCount], romDisplay[romCount]);
                romCount++;
            }
        }
        file = root.openNextFile();
    }

    if (romCount == 0) {
        LOGW(TAG, "No ROM found in SPIFFS");
        String ip = wifiManager.isConnected() ? wifiManager.localIP() : "192.168.4.1";
        String msg = "No ROM\nOpen " + ip + "/nes";
        lv_label_set_text(statusLabel, msg.c_str());
        lv_obj_set_style_text_align(statusLabel, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(statusLabel, LV_ALIGN_CENTER, 0, 0);
        noRomTime = millis();
        noRomShown = true;
        return;
    }

    romFound = true;
    selectedIdx = 0;
    pageManager.setAutoRotate(true);
    updateRomList();
}

void PageNes::destroy() {
    pageManager.setAutoRotate(true);
    if (nesRunning) {
        nesStop();
        unsigned long start = millis();
        while (nesRunning && millis() - start < 2000) {
            delay(10);
        }
    }
    nesActive = false;
    delay(50);
    statusLabel = nullptr;
}

void PageNes::update() {}

bool PageNes::onGamepad(uint8_t btn) {
    (void)btn;
    return false;
}

void PageNes::updateInput() {
    if (noRomShown) {
        if (button.clicked(PIN_BUTTON_1) || button.clicked(PIN_BUTTON_2)) {
            pageManager.goTo(PAGE_CLOCK);
            return;
        }
        if (millis() - noRomTime > 6000) {
            pageManager.goTo(PAGE_CLOCK);
        }
        return;
    }

    if (romFound && romCount > 0 && !nesRunning && !nesActive) {
        if (button.clicked(PIN_BUTTON_2)) {
            selectedIdx = (selectedIdx + 1) % romCount;
            updateRomList();
        }
        if (button.clicked(PIN_BUTTON_1)) {
            strcpy(romPath, romList[selectedIdx]);
            LOGI(TAG, "Selected ROM: %s", romPath);
            pageManager.setAutoRotate(false);
            delay(50);
            lv_timer_handler();
            display.tft().fillScreen(TFT_BLACK);
            nesActive = true;
            nesStart(romPath);
            return;
        }
        if (button.longPressed(PIN_BUTTON_1)) {
            pageManager.goTo(PAGE_CLOCK);
        }
        return;
    }

    if (!nesRunning && nesActive) {
        nesActive = false;
        delay(50);
        pageManager.goTo(PAGE_CLOCK);
        return;
    }

    if (!romFound || !nesRunning) return;

    static uint32_t prevHeld = 0;
    static uint32_t holdMask = 0;
    static unsigned long holdUntil = 0;

    unsigned long now = millis();

    uint32_t held = 0;
    if (gamepad.held(GP_UP))     { held |= NES_INPUT_UP; }
    if (gamepad.held(GP_DOWN))   { held |= NES_INPUT_DOWN; }
    if (gamepad.held(GP_LEFT))   { held |= NES_INPUT_LEFT; }
    if (gamepad.held(GP_RIGHT))  { held |= NES_INPUT_RIGHT; }
    if (gamepad.held(GP_SELECT)) { held |= NES_INPUT_SELECT; }
    if (gamepad.held(GP_START))  { held |= NES_INPUT_START; }
    if (gamepad.held(GP_A) || gamepad.held(GP_X)) { held |= NES_INPUT_A; }
    if (gamepad.held(GP_B) || gamepad.held(GP_Y)) { held |= NES_INPUT_B; }

    uint32_t newPressed = held & ~prevHeld;
    if (newPressed) {
        holdMask |= newPressed;
        holdUntil = now + 30;
    }

    uint32_t active = held;
    if (now < holdUntil) {
        active |= holdMask;
    } else {
        holdMask = 0;
    }

    if (button.isHeld(PIN_BUTTON_1)) active |= NES_INPUT_A;
    if (button.isHeld(PIN_BUTTON_2)) active |= NES_INPUT_B;

    uint32_t mask = ~(active & 0xFF) | 0xFFFFFF00;

    prevHeld = held;
    nesInputWrite(mask);

    if (mask != 0xFFFFFFFF) {
        powerManager.resetActivityTimer();
    }

    if ((gamepad.held(GP_SELECT) && gamepad.held(GP_START)) ||
        (button.isHeld(PIN_BUTTON_1) && button.isHeld(PIN_BUTTON_2))) {
        LOGI(TAG, "NES exit requested");
        nesStop();
    }
}
