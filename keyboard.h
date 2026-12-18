#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

void keyboard_init(void);
char keyboard_poll(void);
void keyboard_feed_scancode(uint8_t sc);

#endif