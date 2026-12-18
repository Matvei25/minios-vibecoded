
#include "graphics.h"
#include "font8x8.h"

#define BACK_BUFFER_ADDR 0x400000

gfx_t gfx;

typedef struct {
    uint32_t fb, width, height, pitch, bpp;
    uint8_t red_mask, red_pos;
    uint8_t green_mask, green_pos;
    uint8_t blue_mask, blue_pos;
} fb_info_t;

#define FB_INFO ((volatile fb_info_t *)0x8400)

void gfx_init(void) {
    gfx.front = (uint8_t *)(uintptr_t)FB_INFO->fb;
    gfx.fb = (uint32_t *)BACK_BUFFER_ADDR;

    gfx.width = FB_INFO->width;
    gfx.height = FB_INFO->height;

    gfx.pitch = gfx.width;
    gfx.front_pitch = FB_INFO->pitch;
    gfx.bpp = FB_INFO->bpp;

    gfx.red_mask = FB_INFO->red_mask;
    gfx.red_pos = FB_INFO->red_pos;
    gfx.green_mask = FB_INFO->green_mask;
    gfx.green_pos = FB_INFO->green_pos;
    gfx.blue_mask = FB_INFO->blue_mask;
    gfx.blue_pos = FB_INFO->blue_pos;

    // ВРЕМЕННЫЙ ТЕСТ RGB
    gfx.red_mask = 8;
    gfx.red_pos = 16;
    gfx.green_mask = 8;
    gfx.green_pos = 8;
    gfx.blue_mask = 8;
    gfx.blue_pos = 0;

    gfx_reset_clip();
}

static uint32_t pack_channel(uint32_t value, uint8_t size, uint8_t pos) {
    if (!size || size > 8) return 0;

    uint32_t max = (1u << size) - 1;
    return (((value * max + 127) / 255) << pos);
}

static uint32_t pack_pixel(uint32_t color) {
    uint32_t r = (color >> 16) & 255;
    uint32_t g = (color >> 8) & 255;
    uint32_t b = color & 255;

    return pack_channel(r, gfx.red_mask, gfx.red_pos) |
           pack_channel(g, gfx.green_mask, gfx.green_pos) |
           pack_channel(b, gfx.blue_mask, gfx.blue_pos);
}

void gfx_set_clip(int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }

    if (x > (int)gfx.width) x = gfx.width;
    if (y > (int)gfx.height) y = gfx.height;

    if (x + w > (int)gfx.width) w = gfx.width - x;
    if (y + h > (int)gfx.height) h = gfx.height - y;

    if (w < 0) w = 0;
    if (h < 0) h = 0;

    gfx.clip_x = x;
    gfx.clip_y = y;
    gfx.clip_w = w;
    gfx.clip_h = h;
}

void gfx_reset_clip(void) {
    gfx.clip_x = 0;
    gfx.clip_y = 0;
    gfx.clip_w = gfx.width;
    gfx.clip_h = gfx.height;
}

void gfx_blit_rect(int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }

    if (x + w > (int)gfx.width) w = gfx.width - x;
    if (y + h > (int)gfx.height) h = gfx.height - y;

    if (w <= 0 || h <= 0) return;

    uint32_t bytespp = (gfx.bpp + 7) / 8;
    if (bytespp < 2 || bytespp > 4) return;

    for (int j = 0; j < h; j++) {
        uint32_t *src = &gfx.fb[(y + j) * gfx.pitch + x];

        uint8_t *dst = gfx.front +
            (y + j) * gfx.front_pitch + x * bytespp;

        for (int i = 0; i < w; i++) {
            uint32_t pixel = pack_pixel(src[i]);

            for (uint32_t k = 0; k < bytespp; k++)
                dst[i * bytespp + k] = pixel >> (k * 8);
        }
    }
}

void gfx_blit(void) {
    gfx_blit_rect(0, 0, gfx.width, gfx.height);
}

void gfx_fillrect(int x, int y, int w, int h, uint32_t color) {
    int cx1 = gfx.clip_x + gfx.clip_w;
    int cy1 = gfx.clip_y + gfx.clip_h;

    if (x < gfx.clip_x) {
        w -= gfx.clip_x - x;
        x = gfx.clip_x;
    }

    if (y < gfx.clip_y) {
        h -= gfx.clip_y - y;
        y = gfx.clip_y;
    }

    if (x + w > cx1) w = cx1 - x;
    if (y + h > cy1) h = cy1 - y;

    if (w <= 0 || h <= 0) return;

    for (int j = 0; j < h; j++) {
        uint32_t *row = &gfx.fb[(y + j) * gfx.pitch + x];

        for (int i = 0; i < w; i++)
            row[i] = color;
    }
}

void gfx_rect(int x, int y, int w, int h, uint32_t color) {
    if (w <= 0 || h <= 0) return;

    gfx_fillrect(x, y, w, 1, color);
    gfx_fillrect(x, y + h - 1, w, 1, color);
    gfx_fillrect(x, y, 1, h, color);
    gfx_fillrect(x + w - 1, y, 1, h, color);
}

void gfx_putchar(int x, int y, char c, uint32_t fg, uint32_t bg) {
    if (c < 32 || c > 126) return;

    const uint8_t *glyph = font8x8[(int)c - 32];

    for (int row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];

        for (int col = 0; col < 8; col++) {
            uint32_t color =
                (bits & (0x80 >> col)) ? fg : bg;

            gfx_pixel(x + col, y + row, color);
        }
    }
}

void gfx_text(int x, int y, const char *s, uint32_t fg, uint32_t bg) {
    while (*s) {
        gfx_putchar(x, y, *s++, fg, bg);
        x += 8;
    }
}
