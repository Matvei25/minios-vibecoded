#include "graphics.h"
#include "keyboard.h"
#include "mouse.h"
#include "desktop.h"

static int counter = 0;

static void counter_draw(window_t *w) {
    char buf[16];
    int n = counter, i = 0;
    if (n == 0) buf[i++] = '0';
    else {
        char tmp[16]; int j = 0;
        while (n > 0) { tmp[j++] = '0' + n % 10; n /= 10; }
        while (j--) buf[i++] = tmp[j];
    }
    buf[i] = 0;

    gfx_text(w->x + 12, w->y + 40, "Counter:", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 60, buf, w->fg, w->bg);

    gfx_fillrect(w->x + 12, w->y + 90, 100, 28, RGB(60, 120, 200));
    gfx_rect(w->x + 12, w->y + 90, 100, 28, RGB(30, 60, 130));
    gfx_text(w->x + 24, w->y + 100, "Increment", C_WHITE, RGB(60, 120, 200));
}

static void counter_click(window_t *w, int lx, int ly, int btn) {
    if (lx >= 12 && lx < 112 && ly >= 90 && ly < 118)
        counter++;
}

static window_t win_counter = {
    .x = 100, .y = 80, .w = 240, .h = 180,
    .title = "Counter",
    .bg = RGB(240, 240, 240), .fg = C_BLACK,
    .border = RGB(50, 50, 70),
    .titlebar = RGB(70, 120, 200), .title_fg = C_WHITE,
    .on_draw = counter_draw,
    .on_click = counter_click,
};

static void about_draw(window_t *w) {
    gfx_text(w->x + 12, w->y + 36, "MiniOS Desktop", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 56, "C + x86 asm", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 80, "Drag title bars.", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 96, "Click x to close.", w->fg, w->bg);
}

static window_t win_about = {
    .x = 420, .y = 220, .w = 260, .h = 140,
    .title = "About",
    .bg = RGB(240, 240, 240), .fg = C_BLACK,
    .border = RGB(50, 50, 70),
    .titlebar = RGB(120, 180, 90), .title_fg = C_WHITE,
    .on_draw = about_draw,
};

static void placeholder_draw(window_t *w) {
    gfx_text(w->x + 12, w->y + 40,
             "Coming soon!", w->fg, w->bg);
}

#define APP_WINDOW(name, caption, px, py) \
    static window_t name = { \
        .x = px, .y = py, .w = 300, .h = 200, \
        .title = caption, \
        .bg = RGB(240, 240, 240), \
        .fg = C_BLACK, \
        .border = RGB(50, 50, 70), \
        .titlebar = RGB(70, 120, 200), \
        .title_fg = C_WHITE, \
        .on_draw = placeholder_draw \
    }

APP_WINDOW(win_terminal, "Terminal", 100, 80);
APP_WINDOW(win_notepad, "Notepad", 130, 100);
APP_WINDOW(win_calculator, "Calculator", 160, 120);
APP_WINDOW(win_file_manager, "File Manager", 190, 140);

void app_launch(int id) {
    window_t *w = 0;

    switch (id) {
        case APP_TERMINAL:     w = &win_terminal; break;
        case APP_NOTEPAD:      w = &win_notepad; break;
        case APP_CALCULATOR:   w = &win_calculator; break;
        case APP_FILE_MANAGER: w = &win_file_manager; break;
        case APP_COUNTER:      w = &win_counter; break;
        case APP_ABOUT:        w = &win_about; break;
        case APP_HALT:
            desktop.running = 0;
            return;
    }

    if (!w) return;

    // Если окно уже открыто, перемещаем его наверх.
    for (int i = 0; i < desktop.count; i++) {
        if (desktop.windows[i] == w) {
            desktop_remove(w);
            break;
        }
    }

    desktop_add(w);
    desktop_dirty(w->x, w->y, w->w, w->h);
}

void kernel_main(void) {
    gfx_init();
    keyboard_init();
    mouse_init();
    desktop_init();

    desktop_render();

    while (desktop.running) {
        int had_input = 0;

        char key = keyboard_poll();

        if (key)
            had_input = 1;

        // debug keyboard
        /*
        if (key) {
            if (key == '\n')
                gfx_text(10, 10, "ENTER PRESSED", C_WHITE, C_BLUE);
            else if (key == '\b')
                gfx_text(10, 10, "BACKSPACE", C_WHITE, C_BLUE);
            else
                gfx_putchar(10, 10, key, C_WHITE, C_BLUE);

            gfx_blit_rect(0, 0, gfx.width, gfx.height);
        }
        */

        while (mouse_poll()) had_input = 1;

        /* Обрабатываем и рендерим только если что-то произошло */
        if (had_input || desktop.active_drag) {
            desktop_step();
            desktop_render();
        }
    }

    for (;;) {
    __asm__ volatile ("cli; hlt");
}
}