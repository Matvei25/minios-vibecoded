#include "graphics.h"
#include "font8x8.h"

#define BACK_BUFFER_ADDR 0x400000

gfx_t gfx;

typedef struct { uint32_t fb, width, height, pitch, bpp; } fb_info_t;
#define FB_INFO ((volatile fb_info_t *)0x8400)

void gfx_init(void) {
    gfx.front  = (uint32_t *)FB_INFO->fb;
    gfx.fb     = (uint32_t *)BACK_BUFFER_ADDR;
    gfx.width  = FB_INFO->width;
    gfx.height = FB_INFO->height;
    gfx.pitch  = FB_INFO->pitch / 4;
    gfx.bpp    = FB_INFO->bpp;
    gfx.clip_x = 0;
    gfx.clip_y = 0;
    gfx.clip_w = gfx.width;
    gfx.clip_h = gfx.height;
}

void gfx_set_clip(int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int)gfx.width)  w = gfx.width  - x;
    if (y + h > (int)gfx.height) h = gfx.height - y;
    if (w < 0) w = 0;
    if (h < 0) h = 0;
    gfx.clip_x = x; gfx.clip_y = y;
    gfx.clip_w = w; gfx.clip_h = h;
}

void gfx_reset_clip(void) {
    gfx.clip_x = 0; gfx.clip_y = 0;
    gfx.clip_w = gfx.width; gfx.clip_h = gfx.height;
}

void gfx_blit(void) {
    uint32_t *dst = gfx.front;
    uint32_t *src = gfx.fb;
    uint32_t n   = gfx.pitch * gfx.height;
    __asm__ volatile("cld; rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(n) : : "memory");
}

void gfx_blit_rect(int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int)gfx.width)  w = gfx.width  - x;
    if (y + h > (int)gfx.height) h = gfx.height - y;
    if (w <= 0 || h <= 0) return;

    for (int j = 0; j < h; j++) {
        uint32_t *dst = &gfx.front[(y + j) * gfx.pitch + x];
        uint32_t *src = &gfx.fb   [(y + j) * gfx.pitch + x];
        __asm__ volatile("cld; rep movsl"
                         : "+D"(dst), "+S"(src), "+c"((uint32_t)w) : : "memory");
    }
}

void gfx_fillrect(int x, int y, int w, int h, uint32_t color) {
    int cx1 = gfx.clip_x + gfx.clip_w;
    int cy1 = gfx.clip_y + gfx.clip_h;
    if (x < gfx.clip_x) { w -= (gfx.clip_x - x); x = gfx.clip_x; }
    if (y < gfx.clip_y) { h -= (gfx.clip_y - y); y = gfx.clip_y; }
    if (x + w > cx1) w = cx1 - x;
    if (y + h > cy1) h = cy1 - y;
    if (w <= 0 || h <= 0) return;

    for (int j = 0; j < h; j++) {
        uint32_t *row = &gfx.fb[(y + j) * gfx.pitch + x];
        for (int i = 0; i < w; i++) row[i] = color;
    }
}

void gfx_rect(int x, int y, int w, int h, uint32_t color) {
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
            uint32_t color = (bits & (0x80 >> col)) ? fg : bg;
            gfx_pixel(x + col, y + row, color);
        }
    }
}

void gfx_text(int x, int y, const char *s, uint32_t fg, uint32_t bg) {
    while (*s) { gfx_putchar(x, y, *s++, fg, bg); x += 8; }
}