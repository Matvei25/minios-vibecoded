#ifndef GRAPHICS_H
#define GRAPHICS_H
#include <stdint.h>

typedef struct {
    uint32_t *fb;
    uint8_t *front;

    uint32_t width, height;
    uint32_t pitch;       // stride backbuffer в пикселях
    uint32_t front_pitch; // stride framebuffer в байтах
    uint32_t bpp;

    uint8_t red_mask, red_pos;
    uint8_t green_mask, green_pos;
    uint8_t blue_mask, blue_pos;

    int clip_x, clip_y, clip_w, clip_h;
} gfx_t;

extern gfx_t gfx;

void gfx_init(void);
void gfx_blit(void);                    /* весь экран (редко нужен) */
void gfx_blit_rect(int x, int y, int w, int h);   /* только регион */
void gfx_set_clip(int x, int y, int w, int h);
void gfx_reset_clip(void);
void gfx_fillrect(int x, int y, int w, int h, uint32_t color);
void gfx_rect(int x, int y, int w, int h, uint32_t color);
void gfx_putchar(int x, int y, char c, uint32_t fg, uint32_t bg);
void gfx_text(int x, int y, const char *s, uint32_t fg, uint32_t bg);

static inline int gfx_in_clip(int x, int y) {
    return x >= gfx.clip_x && y >= gfx.clip_y &&
           x < gfx.clip_x + gfx.clip_w &&
           y < gfx.clip_y + gfx.clip_h;
}

static inline void gfx_pixel(int x, int y, uint32_t color) {
    if ((unsigned)x >= gfx.width || (unsigned)y >= gfx.height) return;
    if (!gfx_in_clip(x, y)) return;
    gfx.fb[y * gfx.pitch + x] = color;
}

#define RGB(r,g,b) (((uint32_t)(r)<<16) | ((uint32_t)(g)<<8) | (uint32_t)(b))
#define C_BLACK  RGB(0,0,0)
#define C_WHITE  RGB(255,255,255)
#define C_RED    RGB(220,60,60)
#define C_BLUE   RGB(60,90,200)
#define C_GRAY   RGB(180,180,180)

#endif