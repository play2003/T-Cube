#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <lvgl.h>

#pragma pack(push, 1)
struct BMPHeader {
    uint16_t bfType = 0x4D42;
    uint32_t bfSize;
    uint16_t bfReserved1 = 0;
    uint16_t bfReserved2 = 0;
    uint32_t bfOffBits = 54;
};
struct BMPInfoHeader {
    uint32_t biSize = 40;
    int32_t biWidth;
    int32_t biHeight;
    uint16_t biPlanes = 1;
    uint16_t biBitCount = 24;
    uint32_t biCompression = 0;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter = 2835;
    int32_t biYPelsPerMeter = 2835;
    uint32_t biClrUsed = 0;
    uint32_t biClrImportant = 0;
};
#pragma pack(pop)

static lv_disp_draw_buf_t draw_buf;
static lv_color_t *buf;
static lv_disp_drv_t disp_drv;
static lv_disp_t *disp;

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    lv_disp_flush_ready(drv);
}

static void rgb565_to_bmp_row(uint8_t *dst, lv_color_t *src, int w) {
    for (int x = 0; x < w; x++) {
        uint16_t c = src[x].full;
        uint8_t r = (c >> 8) & 0xF8;
        uint8_t g = (c >> 3) & 0xFC;
        uint8_t b = (c << 3) & 0xF8;
        dst[x * 3 + 0] = b;
        dst[x * 3 + 1] = g;
        dst[x * 3 + 2] = r;
    }
}

static bool save_bmp(const char *path, lv_color_t *pixels, int w, int h) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    int rowSize = w * 3;
    int stride = ((rowSize + 3) / 4) * 4;
    BMPHeader header;
    BMPInfoHeader info;
    info.biWidth = w;
    info.biHeight = h;
    info.biSizeImage = stride * h;
    header.bfSize = 54 + info.biSizeImage;
    fwrite(&header, sizeof(header), 1, f);
    fwrite(&info, sizeof(info), 1, f);
    uint8_t *rowBuf = (uint8_t *)malloc(stride);
    memset(rowBuf, 0, stride);
    for (int y = 0; y < h; y++) {
        rgb565_to_bmp_row(rowBuf, pixels + y * w, w);
        int bmpRow = h - 1 - y;
        fseek(f, 54 + bmpRow * stride, SEEK_SET);
        fwrite(rowBuf, stride, 1, f);
    }
    free(rowBuf);
    fclose(f);
    return true;
}

static void render_clock() {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);

    lv_style_t styleTime, styleDate;
    lv_style_init(&styleTime);
    lv_style_set_text_color(&styleTime, lv_color_white());
    lv_style_set_text_font(&styleTime, &lv_font_montserrat_48);
    lv_style_init(&styleDate);
    lv_style_set_text_color(&styleDate, lv_color_hex(0xaaaaaa));
    lv_style_set_text_font(&styleDate, &lv_font_montserrat_14);

    lv_obj_t *timeLabel = lv_label_create(scr);
    lv_obj_add_style(timeLabel, &styleTime, 0);
    lv_label_set_text(timeLabel, "10:30:45");
    lv_obj_align(timeLabel, LV_ALIGN_CENTER, 0, -15);

    lv_obj_t *dateLabel = lv_label_create(scr);
    lv_obj_add_style(dateLabel, &styleDate, 0);
    lv_label_set_text(dateLabel, "2026-07-19 Sun");
    lv_obj_align(dateLabel, LV_ALIGN_CENTER, 0, 25);

    lv_obj_t *batLabel = lv_label_create(scr);
    lv_obj_set_style_text_color(batLabel, lv_color_hex(0x4CAF50), 0);
    lv_label_set_text(batLabel, "Bat: 72%");
    lv_obj_align(batLabel, LV_ALIGN_TOP_LEFT, 5, 5);

    lv_obj_t *wifiLabel = lv_label_create(scr);
    lv_obj_set_style_text_font(wifiLabel, &lv_font_montserrat_20, 0);
    lv_label_set_text(wifiLabel, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(wifiLabel, lv_color_hex(0x4CAF50), 0);
    lv_obj_align_to(wifiLabel, batLabel, LV_ALIGN_OUT_RIGHT_MID, 6, 0);

    lv_obj_t *hint = lv_label_create(scr);
    lv_obj_set_style_text_color(hint, lv_color_hex(0x555555), 0);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);
    lv_label_set_text(hint, "1/6 时钟");
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -5);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    lv_init();
    buf = (lv_color_t *)malloc(TFT_HOR_RES * TFT_VER_RES * sizeof(lv_color_t));
    lv_disp_draw_buf_init(&draw_buf, buf, NULL, TFT_HOR_RES * TFT_VER_RES);
    lv_disp_drv_init(&disp_drv);
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf;
    disp_drv.hor_res = TFT_HOR_RES;
    disp_drv.ver_res = TFT_VER_RES;
    disp = lv_disp_drv_register(&disp_drv);
    render_clock();
    lv_tick_inc(100);
    lv_timer_handler();
    lv_obj_t *scr = lv_scr_act();
    lv_img_dsc_t *snap = lv_snapshot_take(scr, LV_IMG_CF_TRUE_COLOR);
    bool ok = false;
    if (snap) {
        lv_color_t *px = (lv_color_t *)snap->data;
        ok = save_bmp("screenshot.bmp", px, snap->header.w, snap->header.h);
        lv_snapshot_free(snap);
    }
    if (ok) printf("saved screenshot.bmp (320x170)\n");
    free(buf);
    return ok ? 0 : 1;
}