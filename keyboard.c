
#include "keyboard.h"
#include <stdint.h>

static int shift = 0;
static int caps = 0;

#define KEY_QUEUE_SIZE 64

static uint8_t key_queue[KEY_QUEUE_SIZE];
static volatile unsigned int key_head = 0;
static volatile unsigned int key_tail = 0;

void keyboard_feed_scancode(uint8_t sc) {
    unsigned int next = (key_head + 1) % KEY_QUEUE_SIZE;
    if (next == key_tail) return;

    key_queue[key_head] = sc;
    key_head = next;
}

static const char normal[128] = {
    [2]='1', [3]='2', [4]='3', [5]='4',
    [6]='5', [7]='6', [8]='7', [9]='8',
    [10]='9', [11]='0', [12]='-', [13]='=',
    [14]='\b', [15]='\t',
    [16]='q', [17]='w', [18]='e', [19]='r',
    [20]='t', [21]='y', [22]='u', [23]='i',
    [24]='o', [25]='p', [26]='[', [27]=']',
    [28]='\n',
    [30]='a', [31]='s', [32]='d', [33]='f',
    [34]='g', [35]='h', [36]='j', [37]='k',
    [38]='l', [39]=';', [40]='\'',
    [41]='`', [43]='\\',
    [44]='z', [45]='x', [46]='c', [47]='v',
    [48]='b', [49]='n', [50]='m',
    [51]=',', [52]='.', [53]='/',
    [57]=' '
};

static const char shifted[128] = {
    [2]='!', [3]='@', [4]='#', [5]='$',
    [6]='%', [7]='^', [8]='&', [9]='*',
    [10]='(', [11]=')', [12]='_', [13]='+',
    [16]='Q', [17]='W', [18]='E', [19]='R',
    [20]='T', [21]='Y', [22]='U', [23]='I',
    [24]='O', [25]='P', [26]='{', [27]='}',
    [30]='A', [31]='S', [32]='D', [33]='F',
    [34]='G', [35]='H', [36]='J', [37]='K',
    [38]='L', [39]=':', [40]='"',
    [41]='~', [43]='|',
    [44]='Z', [45]='X', [46]='C', [47]='V',
    [48]='B', [49]='N', [50]='M',
    [51]='<', [52]='>', [53]='?',
    [57]=' '
};

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void keyboard_init(void) {
    shift = 0;
    caps = 0;

    while (inb(0x64) & 1)
        (void)inb(0x60);
}

char keyboard_poll(void) {
    if (key_tail == key_head)
        return 0;

    uint8_t sc = key_queue[key_tail];
    key_tail = (key_tail + 1) % KEY_QUEUE_SIZE;

    if (sc == 0x2A || sc == 0x36) {
        shift = 1;
        return 0;
    }

    if (sc == 0xAA || sc == 0xB6) {
        shift = 0;
        return 0;
    }

    if (sc == 0x3A) {
        caps = !caps;
        return 0;
    }

    if (sc & 0x80)
        return 0;

    char c = shift ? shifted[sc] : normal[sc];

    if (caps && c >= 'a' && c <= 'z')
        c -= 'a' - 'A';
    else if (caps && c >= 'A' && c <= 'Z')
        c += 'a' - 'A';

    return c;
}
