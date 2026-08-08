#include "nes_osd.h"
#include "display.h"
#include "config.h"
#include "logger.h"

#include <freertos/FreeRTOS.h>
#include <freertos/timers.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <esp_heap_caps.h>
#include <esp_task_wdt.h>
#include <string.h>
#include <stdio.h>

extern "C" {
#include <noftypes.h>
#include <event.h>
#include <gui.h>
#include <log.h>
#include <nes/nes.h>
#include <nes/nes_pal.h>
#include <nes/nesinput.h>
#include <nofconfig.h>
#include <osd.h>
#include <nofrendo.h>
}

static const char *TAG = "NES";

volatile uint32_t nesInputState = 0xFFFFFFFF;
volatile bool nesActive = false;
volatile bool nesQuitRequested = false;
volatile bool nesRunning = false;

static portMUX_TYPE nesMux = portMUX_INITIALIZER_UNLOCKED;

void nesInputWrite(uint32_t mask) {
    portENTER_CRITICAL(&nesMux);
    nesInputState = mask;
    portEXIT_CRITICAL(&nesMux);
}

uint32_t nesInputRead() {
    uint32_t val;
    portENTER_CRITICAL(&nesMux);
    val = nesInputState;
    portEXIT_CRITICAL(&nesMux);
    return val;
}

#define NES_SCREEN_WIDTH  256
#define NES_SCREEN_HEIGHT 240
#define NES_VISIBLE_HEIGHT 170
#define NES_LINE_OFFSET   ((NES_SCREEN_HEIGHT - NES_VISIBLE_HEIGHT) / 2)
#define NES_FRAME_X       ((TFT_HOR_RES - NES_SCREEN_WIDTH) / 2)

static TimerHandle_t nesTimer = NULL;
static TaskHandle_t nesVideoTaskHandle = NULL;
static QueueHandle_t nesVidQueue = NULL;

static uint16_t myPalette[256];
static uint16_t lineBuf[TFT_HOR_RES];

extern "C" void *mem_alloc(int size, bool prefer_fast_memory) {
    (void)prefer_fast_memory;
    return malloc(size);
}

static int osd_init_sound(void) { return 0; }
static void osd_stopsound(void) {}
static void do_audio_frame(void) {}
extern "C" void osd_setsound(void (*playfunc)(void *buffer, int length)) { (void)playfunc; }

extern "C" void display_init() {}

extern "C" void display_write_frame(const uint8_t *data[]) {
    TFT_eSPI &tft = display.tft();
    tft.startWrite();
    tft.setAddrWindow(0, 0, TFT_HOR_RES, NES_VISIBLE_HEIGHT);
    for (int i = 0; i < NES_VISIBLE_HEIGHT; i++) {
        const uint8_t *src = data[i];
        for (int x = 0; x < TFT_HOR_RES; x++) {
            int sx = x * NES_SCREEN_WIDTH / TFT_HOR_RES;
            lineBuf[x] = myPalette[src[sx]];
        }
        tft.pushColors(lineBuf, TFT_HOR_RES, false);
    }
    tft.endWrite();
}

extern "C" void display_clear() {
    display.tft().fillScreen(TFT_BLACK);
}

static bitmap_t *myBitmap;
static uint8_t nesFb[NES_SCREEN_HEIGHT * NES_SCREEN_WIDTH];

static SemaphoreHandle_t nesDisplayDoneSem = NULL;

static void videoTask(void *arg) {
    const uint8_t *lines[NES_VISIBLE_HEIGHT];
    for (int i = 0; i < NES_VISIBLE_HEIGHT; i++) {
        lines[i] = nesFb + (NES_LINE_OFFSET + i) * NES_SCREEN_WIDTH;
    }
    int dummy;
    while (1) {
        if (xQueueReceive(nesVidQueue, &dummy, pdMS_TO_TICKS(2000)) != pdTRUE) {
            esp_task_wdt_reset();
            if (nesQuitRequested) break;
            continue;
        }
        esp_task_wdt_reset();
        display_write_frame(lines);
        xSemaphoreGive(nesDisplayDoneSem);
    }
    vTaskDelete(NULL);
}

static int vid_init_cb(int width, int height) {
    LOGI(TAG, "vid_init_cb(%d,%d)", width, height);
    (void)width; (void)height; return 0;
}
static void vid_shutdown_cb(void) {}
static int vid_set_mode_cb(int width, int height) { (void)width; (void)height; return 0; }

static void set_palette(rgb_t *pal) {
    LOGI(TAG, "set_palette called");
    for (int i = 0; i < 256; i++) {
        uint16_t c = (pal[i].b >> 3) | ((pal[i].g >> 2) << 5) | ((pal[i].r >> 3) << 11);
        myPalette[i] = (c >> 8) | ((c & 0xFF) << 8);
    }
}

static void clear_cb(uint8 color) {
    LOGI(TAG, "clear_cb called");
    (void)color;
}

static bitmap_t *lock_write_cb(void) {
    LOGI(TAG, "lock_write_cb");
    myBitmap = bmp_createhw(nesFb, NES_SCREEN_WIDTH, NES_SCREEN_HEIGHT, NES_SCREEN_WIDTH);
    return myBitmap;
}

static void free_write_cb(int num_dirties, rect_t *dirty_rects) {
    (void)num_dirties; (void)dirty_rects;
    bmp_destroy(&myBitmap);
}

static void custom_blit_cb(bitmap_t *bmp, int num_dirties, rect_t *dirty_rects) {
    (void)bmp; (void)num_dirties; (void)dirty_rects;
    int token = 1;
    xQueueOverwrite(nesVidQueue, &token);
    xSemaphoreTake(nesDisplayDoneSem, pdMS_TO_TICKS(100));
    do_audio_frame();
}

static viddriver_t sdlDriver = {
    "T-Cube NES",
    vid_init_cb,
    vid_shutdown_cb,
    vid_set_mode_cb,
    set_palette,
    clear_cb,
    lock_write_cb,
    free_write_cb,
    custom_blit_cb,
    false
};

extern "C" void osd_getvideoinfo(vidinfo_t *info) {
    info->default_width = NES_SCREEN_WIDTH;
    info->default_height = NES_SCREEN_HEIGHT;
    info->driver = &sdlDriver;
}

extern "C" void osd_getsoundinfo(sndinfo_t *info) {
    info->sample_rate = 22050;
    info->bps = 16;
}

extern "C" uint32_t controller_read_input();

static void osd_initinput() {}

static void osd_freeinput(void) {}

extern "C" void osd_getinput(void) {
    const int ev[32] = {
        event_joypad1_up, event_joypad1_down, event_joypad1_left, event_joypad1_right,
        event_joypad1_select, event_joypad1_start, event_joypad1_a, event_joypad1_b,
        event_state_save, event_state_load, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    static int oldb = 0xffff;
    uint32_t b = controller_read_input();
    uint32_t chg = b ^ oldb;
    int x;
    oldb = b;
    event_t evh;
    for (x = 0; x < 16; x++) {
        if (chg & 1) {
            evh = event_get(ev[x]);
            if (evh)
                evh((b & 1) ? INP_STATE_BREAK : INP_STATE_MAKE);
        }
        chg >>= 1;
        b >>= 1;
    }
}

extern "C" void osd_getmouse(int *x, int *y, int *button) {
    (void)x; (void)y; (void)button;
}

extern "C" uint32_t controller_read_input() {
    if (nesQuitRequested) {
        LOGI(TAG, "Quit requested, calling poweroff + main_quit");
        nes_poweroff();
        main_quit();
    }
    uint32_t val = nesInputRead();
    static int dbg_cnt = 0;
    if (val != 0xFFFFFFFF && (++dbg_cnt & 0x3F) == 0) {
        LOGI(TAG, "NES task sees input: %08X", val);
    }
    return val;
}

extern "C" void controller_init() {}

static int logprint(const char *string) {
    LOGI(TAG, "%s", string);
    return strlen(string);
}

extern "C" int osd_init() {
    nofrendo_log_chain_logfunc(logprint);
    LOGI(TAG, "PSRAM size: %d, free heap: %d", ESP.getPsramSize(), ESP.getFreeHeap());
    if (osd_init_sound())
        return -1;
    display_init();
    nesVidQueue = xQueueCreate(1, sizeof(int));
    nesDisplayDoneSem = xSemaphoreCreateBinary();
    xSemaphoreGive(nesDisplayDoneSem);
    xTaskCreatePinnedToCore(&videoTask, "nesVideo", 4096, NULL, 1, &nesVideoTaskHandle, 1);
    osd_initinput();
    return 0;
}

extern "C" void osd_shutdown() {
    osd_stopsound();
    osd_freeinput();
    if (nesTimer) {
        xTimerStop(nesTimer, 0);
        xTimerDelete(nesTimer, 0);
        nesTimer = NULL;
    }
    int dummy = 0;
    if (nesVidQueue) {
        xQueueOverwrite(nesVidQueue, &dummy);
    }
    if (nesDisplayDoneSem) {
        xSemaphoreGive(nesDisplayDoneSem);
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    if (nesVideoTaskHandle) {
        vTaskDelete(nesVideoTaskHandle);
        nesVideoTaskHandle = NULL;
    }
    if (nesVidQueue) {
        vQueueDelete(nesVidQueue);
        nesVidQueue = NULL;
    }
    if (nesDisplayDoneSem) {
        vSemaphoreDelete(nesDisplayDoneSem);
        nesDisplayDoneSem = NULL;
    }
}

static char configfilename[] = "na";

extern "C" int osd_installtimer(int frequency, void *func, int funcsize,
                                void *counter, int countersize) {
    (void)funcsize; (void)counter; (void)countersize;
    if (nesQuitRequested) {
        LOGI(TAG, "Quit requested, aborting timer install");
        main_eject();
        return -1;
    }
    if (nesTimer) {
        xTimerStop(nesTimer, 0);
        xTimerDelete(nesTimer, 0);
    }
    nesTimer = xTimerCreate("nes", configTICK_RATE_HZ / frequency, pdTRUE, NULL, (TimerCallbackFunction_t)func);
    xTimerStart(nesTimer, 0);
    return 0;
}

extern "C" int osd_main(int argc, char *argv[]) {
    config.filename = configfilename;
    int result = main_loop(argv[0], system_autodetect);
    LOGI(TAG, "main_loop returned %d", result);
    osd_shutdown();
    return result;
}

extern "C" void osd_fullname(char *fullname, const char *shortname) {
    strncpy(fullname, shortname, PATH_MAX);
}

extern "C" char *osd_newextension(char *string, char *ext) {
    size_t l = strlen(string);
    string[l - 3] = ext[1];
    string[l - 2] = ext[2];
    string[l - 1] = ext[3];
    return string;
}

extern "C" int osd_makesnapname(char *filename, int len) {
    (void)filename; (void)len;
    return -1;
}

static void nesTask(void *arg) {
    const char *romPath = (const char *)arg;
    char *argv[1] = { (char *)romPath };
    nesRunning = true;
    LOGI(TAG, "calling nofrendo_main, romPath=%s", romPath);
    int result = nofrendo_main(1, argv);
    LOGI(TAG, "nofrendo_main returned %d", result);
    nesRunning = false;
    vTaskDelete(NULL);
}

void nesStart(const char *romPath) {
    nesQuitRequested = false;
    nesInputState = 0xFFFFFFFF;
    nesRunning = true;
    disableCore0WDT();
    disableCore1WDT();
    xTaskCreatePinnedToCore(&nesTask, "nesEmu", 32768, (void *)romPath, 0, NULL, 0);
}

void nesStop() {
    LOGI(TAG, "nesStop called, nesRunning=%d", (int)nesRunning);
    nesQuitRequested = true;
}
