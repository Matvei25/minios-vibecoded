#include "desktop.h"
#include "graphics.h"
#include "mouse.h"

#define MENU_W 180
#define MENU_ROW 24
#define MENU_H (7 * MENU_ROW + 8)

desktop_t desktop;

static int menu_x(void) {
    return 4;
}

static int menu_y(void) {
    return gfx.height - desktop.taskbar_h - MENU_H;
}

static void draw_trash(void) {
    int x = 24;
    int y = 24;

    gfx_fillrect(x + 5, y + 5, 22, 3, C_WHITE);
    gfx_fillrect(x + 10, y + 1, 12, 3, C_WHITE);
    gfx_rect(x + 7, y + 8, 18, 22, C_WHITE);
    gfx_text(x - 3, y + 36, "Trash", C_WHITE, desktop.wallpaper_bot);
}

static void draw_start_menu(void) {
    if (!desktop.menu_open) return;

    int x = menu_x();
    int y = menu_y();

    gfx_fillrect(x, y, MENU_W, MENU_H, RGB(35, 38, 52));
    gfx_rect(x, y, MENU_W, MENU_H, C_WHITE);

    static const char *items[] = {
        "Terminal",
        "Notepad",
        "Calculator",
        "File Manager",
        "Counter",
        "About",
        "Halt"
    };

    for (int i = 0; i < 7; i++) {
        int ry = y + 4 + i * MENU_ROW;
        gfx_text(x + 12, ry + 7, items[i], C_WHITE,
                 RGB(35, 38, 52));
    }
}

/* ---------- dirty-регионы ---------- */
#define MAX_DIRTY 32
typedef struct { int x, y, w, h; } rect_t;
static rect_t dirty_list[MAX_DIRTY];
static int dirty_count = 0;
static int dirty_full  = 0;

void desktop_dirty(int x, int y, int w, int h) {
    if (dirty_full) return;
    if (dirty_count >= MAX_DIRTY) { dirty_full = 1; return; }
    dirty_list[dirty_count++] = (rect_t){x, y, w, h};
}

static void dirty_clear(void) { dirty_count = 0; dirty_full = 0; }

/* ---------- инициализация ---------- */
void desktop_init(void) {
    desktop.count = 0;
    desktop.focused = 0;
    desktop.active_drag = 0;
    desktop.taskbar_h = 32;
    desktop.wallpaper_top = RGB(45, 100, 200);
    desktop.wallpaper_bot = RGB(15, 35, 90);
    desktop.taskbar_bg = RGB(30, 30, 40);
    desktop.taskbar_fg = RGB(230, 230, 240);
    desktop.running = 1;
    desktop.menu_open = 0;
    dirty_clear();
    dirty_full = 1;                  /* первый кадр — полностью */
}

void desktop_add(window_t *w) {
    if (desktop.count >= MAX_WINDOWS) return;
    desktop.windows[desktop.count++] = w;
    desktop.focused = w;
    desktop_dirty(w->x, w->y, w->w, w->h);
}

void desktop_remove(window_t *w) {
    for (int i = 0; i < desktop.count; i++) {
        if (desktop.windows[i] == w) {
            desktop_dirty(w->x, w->y, w->w, w->h);   /* старое место */
            for (int j = i; j < desktop.count - 1; j++)
                desktop.windows[j] = desktop.windows[j + 1];
            desktop.count--;
            if (desktop.focused == w)
                desktop.focused = desktop.count ? desktop.windows[desktop.count - 1] : 0;
            return;
        }
    }
}

static int raise(window_t *w) {
    int i;
    for (i = 0; i < desktop.count; i++)
        if (desktop.windows[i] == w) break;
    if (i == desktop.count - 1) return 0;      /* уже сверху */
    for (int j = i; j < desktop.count - 1; j++)
        desktop.windows[j] = desktop.windows[j + 1];
    desktop.windows[desktop.count - 1] = w;
    return 1;
}

static int in_win(window_t *w, int x, int y) {
    return x >= w->x && x < w->x + w->w &&
           y >= w->y && y < w->y + w->h;
}

/* ---------- отрисовка сцены (clip-aware) ---------- */

static void draw_wallpaper(void) {
    int y0 = gfx.clip_y;
    int y1 = gfx.clip_y + gfx.clip_h;
    int x0 = gfx.clip_x;
    int x1 = gfx.clip_x + gfx.clip_w;
    if (y0 < 0) y0 = 0;
    if (x0 < 0) x0 = 0;
    if (y1 > (int)gfx.height) y1 = gfx.height;
    if (x1 > (int)gfx.width)  x1 = gfx.width;
    if (y0 >= y1 || x0 >= x1) return;

    uint32_t r1 = (desktop.wallpaper_top >> 16) & 0xFF;
    uint32_t g1 = (desktop.wallpaper_top >>  8) & 0xFF;
    uint32_t b1 =  desktop.wallpaper_top        & 0xFF;
    uint32_t r2 = (desktop.wallpaper_bot >> 16) & 0xFF;
    uint32_t g2 = (desktop.wallpaper_bot >>  8) & 0xFF;
    uint32_t b2 =  desktop.wallpaper_bot        & 0xFF;

    for (int y = y0; y < y1; y++) {
        int t = (y * 256) / (int)gfx.height;
        uint32_t r = (r1 * (256 - t) + r2 * t) >> 8;
        uint32_t g = (g1 * (256 - t) + g2 * t) >> 8;
        uint32_t b = (b1 * (256 - t) + b2 * t) >> 8;
        uint32_t color = (r << 16) | (g << 8) | b;
        uint32_t *row = &gfx.fb[y * gfx.pitch];
        for (int x = x0; x < x1; x++) row[x] = color;
    }
}

static void draw_taskbar(void) {
    int ty = gfx.height - desktop.taskbar_h;
    gfx_fillrect(0, ty, gfx.width, desktop.taskbar_h, desktop.taskbar_bg);
    gfx_fillrect(0, ty, gfx.width, 1, RGB(80, 80, 100));
    gfx_fillrect(4, ty + 4, 64, 24, RGB(60, 130, 220));
    gfx_text(12, ty + 12, "Start", C_WHITE, RGB(60, 130, 220));
    gfx_text(gfx.width - 96, ty + 12, "MiniOS 0.3",
             desktop.taskbar_fg, desktop.taskbar_bg);
}

static void draw_window(window_t *w) {
    gfx_fillrect(w->x, w->y, w->w, w->h, w->bg);
    gfx_rect(w->x, w->y, w->w, w->h, w->border);
    gfx_fillrect(w->x + 1, w->y + 1, w->w - 2, 20, w->titlebar);
    gfx_text(w->x + 8, w->y + 6, w->title, w->title_fg, w->titlebar);
    gfx_fillrect(w->x + w->w - 20, w->y + 3, 16, 16, RGB(220, 60, 60));
    gfx_text(w->x + w->w - 18, w->y + 6, "x", C_WHITE, RGB(220, 60, 60));
    if (w->on_draw) w->on_draw(w);
}

static void draw_cursor(int x, int y) {
    static const uint8_t cur[] = {
        1,0,0,0,0,0,0,0,0,0,  1,1,0,0,0,0,0,0,0,0,
        1,2,1,0,0,0,0,0,0,0,  1,2,2,1,0,0,0,0,0,0,
        1,2,2,2,1,0,0,0,0,0,  1,2,2,2,2,1,0,0,0,0,
        1,2,2,2,2,2,1,0,0,0,  1,2,2,2,2,2,2,1,0,0,
        1,2,2,2,2,2,2,2,1,0,  1,2,2,2,2,2,2,2,2,1,
        1,2,2,2,2,2,1,1,1,1,  1,2,2,2,1,2,1,0,0,0,
        1,2,1,1,1,1,2,1,0,0,  1,1,0,0,0,0,1,2,1,0,
        1,0,0,0,0,0,1,2,1,0,  0,0,0,0,0,0,0,1,1,0,
    };
    for (int j = 0; j < 16; j++)
        for (int i = 0; i < 10; i++) {
            uint8_t p = cur[j * 10 + i];
            if (p == 1) gfx_pixel(x + i, y + j, C_BLACK);
            else if (p == 2) gfx_pixel(x + i, y + j, C_WHITE);
        }
}

static void draw_scene(void) {
    draw_wallpaper();

    draw_trash();

    for (int i = 0; i < desktop.count; i++)
        draw_window(desktop.windows[i]);

    draw_taskbar();
    draw_start_menu();

    draw_cursor(mouse.x, mouse.y);
}

/* ---------- ввод + dirty-трекинг ---------- */


void desktop_step(void) {
    static int prev_mx = -1, prev_my = -1;
    static int prev_left = 0;

    if (prev_mx < 0) {          /* первый вызов: запомнить стартовую позицию */
        prev_mx = mouse.x;
        prev_my = mouse.y;
        prev_left = mouse.left;
    }

    int clicked = mouse.left_clicked;
    int released = mouse.left_released;
    mouse.left_clicked = 0;
    mouse.left_released = 0;

    if (clicked) {
        int handled = 0;
        int ty = gfx.height - desktop.taskbar_h;

        // Кнопка Start
        if (mouse.x >= 4 && mouse.x < 68 &&
            mouse.y >= ty + 4 && mouse.y < ty + 28) {
            desktop.menu_open = !desktop.menu_open;
            desktop_dirty(0, menu_y(), MENU_W, MENU_H);
            desktop_dirty(0, ty, gfx.width, desktop.taskbar_h);
            handled = 1;
        }

        // Пункты меню
        else if (desktop.menu_open &&
                 mouse.x >= menu_x() &&
                 mouse.x < menu_x() + MENU_W &&
                 mouse.y >= menu_y() &&
                 mouse.y < menu_y() + MENU_H) {
            int item = (mouse.y - menu_y() - 4) / MENU_ROW;

            desktop.menu_open = 0;
            desktop_dirty(0, menu_y(), MENU_W, MENU_H);
            desktop_dirty(0, ty, gfx.width, desktop.taskbar_h);

            app_launch(item);
            handled = 1;
        }

        // Клик вне меню закрывает его
        else if (desktop.menu_open) {
            desktop.menu_open = 0;
            desktop_dirty(0, menu_y(), MENU_W, MENU_H);
            desktop_dirty(0, ty, gfx.width, desktop.taskbar_h);
            handled = 1;
        }

        // Старый обработчик окон
        if (!handled) {
            for (int i = desktop.count - 1; i >= 0; i--) {
                window_t *w = desktop.windows[i];
                if (!in_win(w, mouse.x, mouse.y)) continue;

                window_t *old_top = desktop.focused;
                if (raise(w) && old_top && old_top != w) {
                    desktop_dirty(old_top->x, old_top->y,
                                  old_top->w, old_top->h);
                    desktop_dirty(w->x, w->y, w->w, w->h);
                }
                desktop.focused = w;

                // Крестик
                int bx = w->x + w->w - 20;
                int by = w->y + 3;
                if (mouse.x >= bx && mouse.x < bx + 16 &&
                    mouse.y >= by && mouse.y < by + 16) {
                    desktop_remove(w);
                    break;
                }

                // Перетаскивание окна
                if (mouse.y >= w->y && mouse.y < w->y + 22) {
                    w->dragging = 1;
                    w->drag_off_x = mouse.x - w->x;
                    w->drag_off_y = mouse.y - w->y;
                    desktop.active_drag = w;
                    break;
                }

                // Клик внутри окна
                if (w->on_click) {
                    w->on_click(w, mouse.x - w->x,
                                mouse.y - w->y, 1);
                    desktop_dirty(w->x + 1, w->y + 22,
                                  w->w - 2, w->h - 23);
                }
                break;
            }
        }
    }

    if (released && desktop.active_drag) {
        desktop.active_drag->dragging = 0;
        desktop.active_drag = 0;
    }

    if (mouse.left && desktop.active_drag) {
        window_t *w = desktop.active_drag;
        int nx = mouse.x - w->drag_off_x;
        int ny = mouse.y - w->drag_off_y;

        if (nx < 0) nx = 0;
        if (ny < 0) ny = 0;
        if (nx + w->w > (int)gfx.width)
            nx = gfx.width - w->w;
        if (ny + w->h > (int)gfx.height - desktop.taskbar_h)
            ny = gfx.height - desktop.taskbar_h - w->h;

        if (nx != w->x || ny != w->y) {
            desktop_dirty(w->x, w->y, w->w, w->h);
            w->x = nx;
            w->y = ny;
            desktop_dirty(w->x, w->y, w->w, w->h);
        }
    }

    // Курсор
    if (mouse.x != prev_mx || mouse.y != prev_my) {
        if (prev_mx >= 0 && prev_my >= 0)
            desktop_dirty(prev_mx - 1, prev_my - 1, 12, 18);
        desktop_dirty(mouse.x - 1, mouse.y - 1, 12, 18);
    }

    if (mouse.left != prev_left)
        desktop_dirty(mouse.x - 1, mouse.y - 1, 12, 18);

    prev_mx = mouse.x;
    prev_my = mouse.y;
    prev_left = mouse.left;
}

/* ---------- клавиатура ---------- */

void desktop_key(char c) {
    window_t *w = desktop.focused;
    if (!w || !w->on_key) return;
    w->on_key(w, c);
    desktop_dirty(w->x + 1, w->y + 22, w->w - 2, w->h - 23);
}

/* ---------- рендер ---------- */

void desktop_render(void) {
    if (mouse.x < 0) mouse.x = 0;
    if (mouse.y < 0) mouse.y = 0;
    if (mouse.x >= (int)gfx.width)  mouse.x = gfx.width  - 1;
    if (mouse.y >= (int)gfx.height) mouse.y = gfx.height - 1;

    if (dirty_full) {
        gfx_reset_clip();
        draw_scene();
        gfx_blit();
        dirty_clear();
        return;
    }
    if (dirty_count == 0) return;

    for (int i = 0; i < dirty_count; i++) {
        rect_t r = dirty_list[i];
        if (r.w <= 0 || r.h <= 0) continue;
        gfx_set_clip(r.x, r.y, r.w, r.h);
        draw_scene();
        gfx_reset_clip();
        gfx_blit_rect(r.x, r.y, r.w, r.h);
    }
    dirty_clear();
}