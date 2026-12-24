#ifndef DESKTOP_H
#define DESKTOP_H
#include <stdint.h>

#define MAX_WINDOWS 16

enum {
    APP_TERMINAL,
    APP_NOTEPAD,
    APP_CALCULATOR,
    APP_FILE_MANAGER,
    APP_COUNTER,
    APP_ABOUT,
    APP_HALT
};

typedef struct window window_t;
typedef void (*click_fn)(window_t *w, int lx, int ly, int button);
typedef void (*draw_fn)(window_t *w);
typedef void (*key_fn)(window_t *w, char c);

struct window {
    int x, y, w, h;
    const char *title;
    uint32_t bg, fg, border, titlebar, title_fg;
    click_fn on_click;
    draw_fn  on_draw;
    key_fn   on_key;
    void *user;
    int dragging, drag_off_x, drag_off_y;
};

typedef struct {
    window_t *windows[MAX_WINDOWS];
    int count;
    window_t *focused;
    window_t *active_drag;
    int taskbar_h;
    uint32_t wallpaper_top, wallpaper_bot;
    uint32_t taskbar_bg, taskbar_fg;
    int running;
    int menu_open;
} desktop_t;

extern desktop_t desktop;

void desktop_init(void);
void desktop_add(window_t *w);
void desktop_remove(window_t *w);
void desktop_step(void);
void desktop_key(char c);
void desktop_render(void);
void desktop_dirty(int x, int y, int w, int h);   /* ← новое */
void app_launch(int id);

#endif