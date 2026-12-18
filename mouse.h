/* mouse.h */
#ifndef MOUSE_H
#define MOUSE_H
#include <stdint.h>

typedef struct {
    int x, y, dx, dy;
    int left, right, middle;
    int left_clicked;    /* накопленный клик 0→1 */
    int left_released;   /* накопленный релиз 1→0 */
} mouse_t;

extern mouse_t mouse;

void mouse_init(void);
int  mouse_poll(void);   /* 1 — обработали пакет */

#endif