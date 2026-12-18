/* mouse.c */
#include "mouse.h"
#include "keyboard.h"
#include "graphics.h"

static inline uint8_t inb(uint16_t p) {
    uint8_t r;
    __asm__ volatile("inb %1, %0" : "=a"(r) : "Nd"(p));
    return r;
}
static inline void outb(uint16_t p, uint8_t v) {
    __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(p));
}

mouse_t mouse;

static void wait_w(void) {
    for (int i = 0; i < 100000; i++)
        if (!(inb(0x64) & 2)) return;
}
static void wait_r(void) {
    for (int i = 0; i < 100000; i++)
        if (inb(0x64) & 1) return;
}
static void ms_write(uint8_t v) {
    wait_w(); outb(0x64, 0xD4);
    wait_w(); outb(0x60, v);
}
static uint8_t ms_read(void) { wait_r(); return inb(0x60); }

void mouse_init(void) {
    wait_w(); outb(0x64, 0xA8);              /* enable aux */
    wait_w(); outb(0x64, 0x20);              /* get status */
    wait_r();  uint8_t s = inb(0x60);
    s |= 2;
    wait_w(); outb(0x64, 0x60);
    wait_w(); outb(0x60, s);

    ms_write(0xF6); ms_read();               /* defaults */
    ms_write(0xF4); ms_read();               /* enable reporting */

    mouse.x = gfx.width / 2;
    mouse.y = gfx.height / 2;
}

static uint8_t packet[3];
static int idx = 0;

int mouse_poll(void) {
    int processed = 0;
    while (1) {
        uint8_t st = inb(0x64);
        if (!(st & 1)) break;              /* данных нет */
        uint8_t d = inb(0x60);

        if (!(st & 0x20)) {
            keyboard_feed_scancode(d);
            continue;
        }                               /* клавиатура — пропустить */

        if (idx == 0 && !(d & 0x08))
            continue;

        packet[idx++] = d;
        if (idx < 3) continue;
        idx = 0;

        uint8_t flags = packet[0];
        if (flags & 0xC0) continue;

        mouse.dx = (int8_t)packet[1];
        mouse.dy = -(int8_t)packet[2];
        mouse.x += mouse.dx;
        mouse.y += mouse.dy;
        if (mouse.x < 0) mouse.x = 0;
        if (mouse.y < 0) mouse.y = 0;

        if (mouse.x >= (int)gfx.width)
            mouse.x = gfx.width - 1;

        if (mouse.y >= (int)gfx.height)
            mouse.y = gfx.height - 1;

        int nl = flags & 1;
        if (nl && !mouse.left) mouse.left_clicked  = 1;
        if (!nl && mouse.left) mouse.left_released = 1;
        mouse.left   = nl;
        mouse.right  = (flags >> 1) & 1;
        mouse.middle = (flags >> 2) & 1;
        processed = 1;
    }
    return processed;
}