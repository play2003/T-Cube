#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "button.h"
#include "power.h"
#include "battery.h"
#include "wifi_manager.h"
#include "time_manager.h"
#include "web_content.h"
#include "page_manager.h"
#include "font_cn.h"
#include "qrcode.h"
#include "pages/page_clock.h"
#include "pages/page_weather.h"
#include "pages/page_stickers.h"
#include "scroll_helper.h"
#include "weather_fetch.h"
#include "logger.h"
#include "gamepad.h"
#include "ws_server.h"
#include "nes_osd.h"
#include "pages/page_nes.h"
#include <lvgl.h>
#include <cstdio>
#include <TaskScheduler.h>

static bool portalRequested = false;
static unsigned long portalCooldown = 0;
static lv_obj_t *portalStatusLabel = nullptr;
static lv_obj_t *portalStatusIcon = nullptr;
static uint8_t qrBuf[2][72 * 72 * sizeof(lv_color_t)];

Scheduler runner;

void fastTick();
void portalUITick();
void autoRotateTick();
void scrollTick();
void weatherFetchTick();

Task tFast(5, TASK_FOREVER, &fastTick);
Task tClock(1000, TASK_FOREVER, &PageClock::update);
Task tWeather(5000, TASK_FOREVER, &PageWeather::update);
Task tAutoRotate(AUTO_ROTATE_INTERVAL_MS, TASK_FOREVER, &autoRotateTick);
Task tScroll(100, TASK_FOREVER, &scrollTick);
Task tWeatherFetch(10000, 1, &weatherFetchTick);
Task tPortalUI(1000, TASK_FOREVER, &portalUITick);

void enterPortal() {
    if (millis() - portalCooldown > 3000) {
        portalRequested = true;
    }
}

void setup() {
    loggerInit();
    delay(1000);
    LOGI("Boot", "T-Cube starting...");

    pinMode(PIN_POWER_ON, OUTPUT);
    digitalWrite(PIN_POWER_ON, HIGH);

    display.init();
    LOGI("Boot", "Display OK");

    battery.init();
    wifiManager.init();
    webContent.init();
    timeManager.init();
    LOGI("Boot", "Services OK");

    button.init();
    powerManager.init();
    LOGI("Boot", "HAL OK");

    wifiManager.startWebServer();
    LOGI("Boot", "Web Server OK");

    wsServerInit();

    pageManager.init();
    LOGI("Boot", "PageManager OK");

    if (wifiManager.hasSavedCredentials()) {
        lv_obj_clean(lv_scr_act());
        lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

        lv_obj_t *wTitle = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(wTitle, lv_color_white(), 0);
        lv_obj_set_style_text_font(wTitle, &noto_cjk_l1_20px, 0);
        lv_label_set_text(wTitle, "WiFi 连接");
        lv_obj_align(wTitle, LV_ALIGN_TOP_MID, 0, 5);

        lv_obj_t *wIcon = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(wIcon, lv_color_hex(0xCCCCCC), 0);
        lv_obj_set_style_text_font(wIcon, &lv_font_montserrat_48, 0);
        lv_label_set_text(wIcon, LV_SYMBOL_WIFI);
        lv_obj_align(wIcon, LV_ALIGN_CENTER, 0, -20);

        lv_obj_t *wStatus = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(wStatus, lv_color_hex(0xCCCCCC), 0);
        lv_obj_set_style_text_font(wStatus, &noto_cjk_l1_14px, 0);
        lv_label_set_text(wStatus, "正在连接...");
        lv_obj_align(wStatus, LV_ALIGN_CENTER, 0, 20);

        lv_timer_handler();

        if (wifiManager.connect()) {
            LOGI("WiFi", "Connected, IP: %s", WiFi.localIP().toString().c_str());
            timeManager.syncNTP(true);
            powerManager.onTimeSynced();
            fetchWeather();
        } else {
            LOGW("WiFi", "Connection failed");
            lv_obj_set_style_text_color(wIcon, lv_color_hex(0xFF5722), 0);
            lv_label_set_text(wIcon, LV_SYMBOL_CLOSE);
            lv_obj_set_style_text_color(wStatus, lv_color_hex(0xFF5722), 0);
            lv_label_set_text(wStatus, "连接失败");
            lv_obj_t *wHint = lv_label_create(lv_scr_act());
            lv_obj_set_style_text_color(wHint, lv_color_hex(0x555555), 0);
            lv_obj_set_style_text_font(wHint, &noto_cjk_l1_14px, 0);
            lv_label_set_text(wHint, "[BOOT 长按] 进入配网");
            lv_obj_align(wHint, LV_ALIGN_BOTTOM_MID, 0, -5);
            lv_timer_handler();
            delay(3000);
        }

        pageManager.refresh();
    }

    runner.init();
    tFast.setSchedulingOption(TASK_SCHEDULE_NC);
    tAutoRotate.setSchedulingOption(TASK_SCHEDULE_NC);
    tScroll.setSchedulingOption(TASK_SCHEDULE_NC);
    runner.addTask(tFast);
    runner.addTask(tClock);
    runner.addTask(tWeather);
    runner.addTask(tAutoRotate);
    runner.addTask(tScroll);
    runner.addTask(tWeatherFetch);
    runner.addTask(tPortalUI);
    tFast.enable();
    tClock.enable();
    tWeather.enable();
    tAutoRotate.enable();
    tScroll.enable();
    tPortalUI.enable();

    LOGI("Boot", "Complete. Free heap: %u", ESP.getFreeHeap());
}

void fastTick() {
    bool nesMode = (pageManager.currentPage() == PAGE_NES);

    if (!nesActive) {
        lv_timer_handler();
    }
    button.update();

    if (!nesMode) {
    {
        static lv_obj_t *_lpBar = nullptr;
        static lv_obj_t *_lpLabel = nullptr;
        if (button.isHeld(PIN_BUTTON_1)) {
            unsigned long dur = button.pressDuration(PIN_BUTTON_1);
            if (dur > 200) {
                int pct = (dur * 100) / LONG_PRESS_MS;
                if (pct > 100) pct = 100;
                if (!_lpBar) {
                    _lpBar = lv_bar_create(lv_scr_act());
                    lv_obj_set_size(_lpBar, 120, 8);
                    lv_obj_align(_lpBar, LV_ALIGN_CENTER, 0, 20);
                    lv_obj_set_style_bg_color(_lpBar, lv_color_hex(0x333333), 0);
                    lv_obj_set_style_anim_time(_lpBar, 0, 0);
                    _lpLabel = lv_label_create(lv_scr_act());
                    lv_obj_set_style_text_color(_lpLabel, lv_color_hex(0xCCCCCC), 0);
                    lv_obj_set_style_text_font(_lpLabel, &noto_cjk_l1_14px, 0);
                    lv_obj_align(_lpLabel, LV_ALIGN_CENTER, 0, 42);
                }
                lv_bar_set_value(_lpBar, pct, LV_ANIM_OFF);
                char buf[16];
                snprintf(buf, sizeof(buf), "长按 %d%%", pct);
                lv_label_set_text(_lpLabel, buf);
            }
        } else {
            if (_lpBar) {
                if (lv_obj_is_valid(_lpBar)) lv_obj_del(_lpBar);
                _lpBar = nullptr;
            }
            if (_lpLabel) {
                if (lv_obj_is_valid(_lpLabel)) lv_obj_del(_lpLabel);
                _lpLabel = nullptr;
            }
        }
    }
    }

    if (wifiManager.isPortalActive()) {
        wifiManager.portalTick();

        if (!wifiManager.isPortalActive()) {
            button.reset();
            portalCooldown = millis();
            lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
            lv_timer_handler();
            delay(50);
            pageManager.refresh();
        }
        if (millis() - portalCooldown > 3000 && button.isHeld(PIN_BUTTON_1) && button.pressDuration(PIN_BUTTON_1) >= LONG_PRESS_MS) {
            wifiManager._portalClosed = true;
        }
        return;
    }

    wifiManager.handleClient();

    if (nesMode) {
        while (gamepad.consume() != GP_NONE) {}
        PageNes::updateInput();
        if (nesRunning) {
            powerManager.resetActivityTimer();
        }
    } else {

    if (button.clicked(PIN_BUTTON_1)) {
        powerManager.resetActivityTimer();
        gamepad.press(GP_A);
    }
    if (button.clicked(PIN_BUTTON_2)) {
        powerManager.resetActivityTimer();
        gamepad.press(GP_B);
    }
    if (button.longPressed(PIN_BUTTON_1)) {
        powerManager.resetActivityTimer();
        gamepad.press(GP_START);
    }

    uint8_t gpBtn;
    while ((gpBtn = gamepad.consume()) != GP_NONE) {
        if (gpBtn == GP_START) {
            enterPortal();
            continue;
        }

        if (pageManager.dispatchGamepad(gpBtn)) {
            continue;
        }

        switch (gpBtn) {
            case GP_A:
            case GP_RIGHT:
                pageManager.next();
                break;
            case GP_B:
                if (!scrollHelper.pageDown())
                    pageManager.goTo(PAGE_CLOCK);
                break;
            case GP_LEFT:
                pageManager.goTo((pageManager.currentPage() - 1 + PAGE_COUNT) % PAGE_COUNT);
                break;
            case GP_DOWN:
                scrollHelper.pageDown();
                break;
            case GP_UP:
                scrollHelper.pageUp();
                break;
            case GP_X:
                display.cycleBrightness();
                display.saveBrightness();
                break;
        }
    }
    }

    powerManager.update();
    battery.setCharging(powerManager.isUsbPowered());

    if (powerManager.wasSleeping()) {
        button.reset();
        tWeatherFetch.restart();
    }

    if (portalRequested && !nesMode) {
        portalRequested = false;
        portalCooldown = millis();
        button.reset();
        unsigned long waitStart = millis();
        while (millis() - waitStart < 2000 &&
               (digitalRead(PIN_BUTTON_1) == 0 || digitalRead(PIN_BUTTON_2) == 0)) {
            delay(10);
        }
        button.reset();
        LOGI("Portal", "Starting portal...");
        wifiManager.startConfigPortal();
        lv_obj_clean(lv_scr_act());
        lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

        lv_obj_t *title = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(title, lv_color_white(), 0);
        lv_obj_set_style_text_font(title, &noto_cjk_l1_20px, 0);
        lv_label_set_text(title, "配网模式");
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 5);

        auto _genQR = [](uint8_t *buf, int size, const char *data) {
            lv_obj_t *cv = lv_canvas_create(lv_scr_act());
            lv_canvas_set_buffer(cv, buf, size, size, LV_IMG_CF_TRUE_COLOR);
            lv_canvas_fill_bg(cv, lv_color_white(), LV_OPA_COVER);
            uint8_t *mem = (uint8_t *)malloc(qrcode_getBufferSize(3));
            if (mem) {
                QRCode qr;
                if (qrcode_initText(&qr, mem, 3, ECC_LOW, data) == 0) {
                    int m = qr.size;
                    int qz = 2;
                    int scale = size / (m + qz * 2);
                    int off = (size - m * scale) / 2;
                    for (int y = 0; y < m; y++)
                        for (int x = 0; x < m; x++)
                            if (qrcode_getModule(&qr, y, x))
                                for (int dy = 0; dy < scale; dy++)
                                    for (int dx = 0; dx < scale; dx++)
                                        ((uint16_t *)buf)[(off + y * scale + dy) * size + off + x * scale + dx] = 0x0000;
                }
                free(mem);
            }
            return cv;
        };

        String apData = "WIFI:S:T-Cube;T:WPA;P:12345678;;";
        String urlData;
        if (wifiManager.isConnected()) {
            urlData = "http://" + wifiManager.localIP() + "/";
        } else {
            urlData = "http://192.168.4.1/";
        }

        int qrSize = 72;
        int gap = 30;
        int qrStart = (TFT_HOR_RES - qrSize * 2 - gap) / 2;
        int qrY = 28;

        lv_obj_t *qrAP = _genQR(qrBuf[0], qrSize, apData.c_str());
        lv_obj_align(qrAP, LV_ALIGN_TOP_LEFT, qrStart, qrY);

        lv_obj_t *qrURL = _genQR(qrBuf[1], qrSize, urlData.c_str());
        lv_obj_align(qrURL, LV_ALIGN_TOP_LEFT, qrStart + qrSize + gap, qrY);

        lv_obj_t *apLabel = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(apLabel, lv_color_hex(0xCCCCCC), 0);
        lv_obj_set_style_text_font(apLabel, &noto_cjk_l1_14px, 0);
        lv_label_set_text(apLabel, "AP: T-Cube  密码: 12345678");
        lv_obj_align(apLabel, LV_ALIGN_TOP_LEFT, 10, 110);

        lv_obj_t *urlLabel = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(urlLabel, lv_color_hex(0x4CAF50), 0);
        lv_obj_set_style_text_font(urlLabel, &lv_font_montserrat_14, 0);
        lv_label_set_text(urlLabel, urlData.c_str());
        lv_obj_align(urlLabel, LV_ALIGN_TOP_LEFT, 10, 127);

        portalStatusIcon = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(portalStatusIcon, lv_color_hex(0x555555), 0);
        lv_obj_set_style_text_font(portalStatusIcon, &lv_font_montserrat_14, 0);
        lv_label_set_text(portalStatusIcon, LV_SYMBOL_WIFI);
        lv_obj_align(portalStatusIcon, LV_ALIGN_BOTTOM_LEFT, 10, -5);

        portalStatusLabel = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_color(portalStatusLabel, lv_color_hex(0x555555), 0);
        lv_obj_set_style_text_font(portalStatusLabel, &noto_cjk_l1_14px, 0);
        lv_label_set_text(portalStatusLabel, "等待连接  [BOOT 长按] 退出");
        lv_obj_align_to(portalStatusLabel, portalStatusIcon, LV_ALIGN_OUT_RIGHT_MID, 4, 0);

        lv_timer_handler();
    }
}

void portalUITick() {
    if (!wifiManager.isPortalActive()) return;
    unsigned long now = millis();
    int n = WiFi.softAPgetStationNum();
    if (n > 0) {
        lv_obj_set_style_text_color(portalStatusIcon, lv_color_hex(0x4CAF50), 0);
        lv_obj_set_style_text_color(portalStatusLabel, lv_color_hex(0x4CAF50), 0);
        char buf[40];
        snprintf(buf, sizeof(buf), "已连接 %d 设备  [BOOT 长按] 退出", n);
        lv_label_set_text(portalStatusLabel, buf);
    } else {
        lv_obj_set_style_text_color(portalStatusIcon, lv_color_hex(0x555555), 0);
        lv_obj_set_style_text_color(portalStatusLabel, lv_color_hex(0x555555), 0);
        lv_label_set_text(portalStatusLabel, "等待连接  [BOOT 长按] 退出");
    }
}

void autoRotateTick() {
    if (wifiManager.isPortalActive()) return;
    if (!pageManager.autoRotate()) return;
    pageManager.next();
}

void scrollTick() {
    if (wifiManager.isPortalActive()) return;
    scrollHelper.tick();
}

void weatherFetchTick() {
    if (!fetchWeather()) {
        tWeatherFetch.restart();
    }
}

void loop() {
    runner.execute();
    wsServerLoop();
}