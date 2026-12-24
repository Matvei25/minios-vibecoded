#include "graphics.h"
#include "keyboard.h"
#include "mouse.h"
#include "desktop.h"

/* ---------- helpers ---------- */

static int fmt_uint(char *buf, unsigned int v) {
    char tmp[16]; int n = 0, i = 0;
    if (v == 0) tmp[n++] = '0';
    while (v > 0) { tmp[n++] = '0' + v % 10; v /= 10; }
    while (n--) buf[i++] = tmp[n];
    buf[i] = 0;
    return i;
}

static int fmt_int(char *buf, int v) {
    int i = 0;
    if (v < 0) { buf[i++] = '-'; v = -v; }
    return i + fmt_uint(buf + i, (unsigned int)v);
}

static int str_len(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

/* ---------- Counter ---------- */

static int counter = 0;

static void counter_draw(window_t *w) {
    char buf[16];
    fmt_uint(buf, (unsigned int)counter);

    gfx_text(w->x + 12, w->y + 40, "Counter:", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 60, buf, w->fg, w->bg);

    gfx_fillrect(w->x + 12, w->y + 90, 100, 28, RGB(60, 120, 200));
    gfx_rect(w->x + 12, w->y + 90, 100, 28, RGB(30, 60, 130));
    gfx_text(w->x + 24, w->y + 100, "Increment", C_WHITE, RGB(60, 120, 200));
}

static void counter_click(window_t *w, int lx, int ly, int btn) {
    (void)w; (void)btn;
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

/* ---------- About ---------- */

static void about_draw(window_t *w) {
    gfx_text(w->x + 12, w->y + 36, "MiniOS Desktop 0.3", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 56, "C + x86 asm", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 80, "Drag title bars.", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 96, "Click x to close.", w->fg, w->bg);
    gfx_text(w->x + 12, w->y + 120, "Type in Notepad!", w->fg, w->bg);
}

static window_t win_about = {
    .x = 420, .y = 220, .w = 280, .h = 150,
    .title = "About",
    .bg = RGB(240, 240, 240), .fg = C_BLACK,
    .border = RGB(50, 50, 70),
    .titlebar = RGB(120, 180, 90), .title_fg = C_WHITE,
    .on_draw = about_draw,
};

/* ---------- Notepad ---------- */

#define NOTE_COLS 40
#define NOTE_ROWS 21
#define NOTE_TX 12
#define NOTE_TY 32

static char note[NOTE_ROWS][NOTE_COLS];
static int note_len[NOTE_ROWS];
static int note_r = 0, note_c = 0;

static void notepad_draw(window_t *w) {
    for (int r = 0; r < NOTE_ROWS; r++)
        for (int c = 0; c < note_len[r]; c++)
            gfx_putchar(w->x + NOTE_TX + c * 8, w->y + NOTE_TY + r * 8,
                        note[r][c], w->fg, w->bg);

    /* каретка */
    gfx_fillrect(w->x + NOTE_TX + note_c * 8, w->y + NOTE_TY + note_r * 8,
                 1, 8, C_BLACK);
}

static void notepad_key(window_t *w, char c) {
    (void)w;
    if (c == '\n') {
        if (note_r < NOTE_ROWS - 1) note_r++;
        note_c = note_len[note_r];
        return;
    }
    if (c == '\b') {
        if (note_c > 0) {
            for (int i = note_c - 1; i < note_len[note_r] - 1; i++)
                note[note_r][i] = note[note_r][i + 1];
            note_len[note_r]--;
            note_c--;
        } else if (note_r > 0) {
            note_r--;
            note_c = note_len[note_r];
        }
        return;
    }
    if (c < 32 || c > 126) return;
    if (note_len[note_r] >= NOTE_COLS) {
        if (note_r < NOTE_ROWS - 1) { note_r++; note_c = note_len[note_r]; }
        if (note_len[note_r] >= NOTE_COLS) return;
    }
    for (int i = note_len[note_r]; i > note_c; i--)
        note[note_r][i] = note[note_r][i - 1];
    note[note_r][note_c++] = c;
    note_len[note_r]++;
}

static void notepad_click(window_t *w, int lx, int ly, int btn) {
    (void)w; (void)btn;
    int r = (ly - NOTE_TY) / 8;
    int c = (lx - NOTE_TX) / 8;
    if (r < 0 || r >= NOTE_ROWS) return;
    if (c < 0) c = 0;
    if (c > note_len[r]) c = note_len[r];
    note_r = r;
    note_c = c;
}

static window_t win_notepad = {
    .x = 130, .y = 100, .w = 350, .h = 220,
    .title = "Notepad",
    .bg = RGB(250, 250, 245), .fg = C_BLACK,
    .border = RGB(50, 50, 70),
    .titlebar = RGB(70, 120, 200), .title_fg = C_WHITE,
    .on_draw = notepad_draw,
    .on_click = notepad_click,
    .on_key = notepad_key,
};

/* ---------- Calculator ---------- */

static char calc_expr[32];
static int calc_len = 0;
static int calc_result = 0;
static int calc_showing_result = 0;

static int calc_eval(const char *s) {
    int acc = 0, num = 0;
    char op = '+';
    int i = 0;
    for (;;) {
        num = 0;
        while (s[i] >= '0' && s[i] <= '9') num = num * 10 + (s[i++] - '0');
        if (op == '+') acc += num;
        else if (op == '-') acc -= num;
        else if (op == '*') acc *= num;
        else if (op == '/' && num != 0) acc /= num;
        if (!s[i]) break;
        op = s[i++];
        if (op != '+' && op != '-' && op != '*' && op != '/') break;
    }
    return acc;
}

#define CALC_BTN_W 50
#define CALC_BTN_H 26
#define CALC_BX 10
#define CALC_BY 54
#define CALC_STEP_X (CALC_BTN_W + 4)
#define CALC_STEP_Y (CALC_BTN_H + 4)

static const char *calc_labels[5][4] = {
    { "7", "8", "9", "/" },
    { "4", "5", "6", "*" },
    { "1", "2", "3", "-" },
    { "0", ".", "C", "+" },
    { "=", 0, 0, 0 },
};

static void calc_draw(window_t *w) {
    char buf[24];

    gfx_fillrect(w->x + 10, w->y + 26, w->w - 20, 22, RGB(30, 34, 44));
    gfx_rect(w->x + 10, w->y + 26, w->w - 20, 22, RGB(90, 100, 120));

    if (calc_showing_result) {
        fmt_int(buf, calc_result);
        int n = str_len(buf);
        gfx_text(w->x + w->w - 16 - n * 8, w->y + 33, buf,
                 RGB(120, 230, 140), RGB(30, 34, 44));
    } else {
        for (int i = 0; i < calc_len; i++)
            gfx_putchar(w->x + w->w - 16 - (calc_len - i) * 8, w->y + 33,
                        calc_expr[i], C_WHITE, RGB(30, 34, 44));
    }

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 4; c++) {
            const char *lbl = calc_labels[r][c];
            if (!lbl) continue;
            int bx = w->x + CALC_BX + c * CALC_STEP_X;
            int by = w->y + CALC_BY + r * CALC_STEP_Y;
            int bw = (r == 4) ? (CALC_BTN_W * 4 + 12) : CALC_BTN_W;
            uint32_t col = RGB(225, 228, 235);
            if (r == 3 && c == 2) col = RGB(230, 120, 110);
            if (r == 4) col = RGB(110, 170, 240);
            gfx_fillrect(bx, by, bw, CALC_BTN_H, col);
            gfx_rect(bx, by, bw, CALC_BTN_H, RGB(120, 130, 150));
            gfx_text(bx + (bw - 8) / 2, by + 9, lbl, C_BLACK, col);
        }
    }
}

static void calc_press(char k) {
    if (k == 'C') {
        calc_len = 0; calc_expr[0] = 0;
        calc_showing_result = 0;
        return;
    }
    if (k == '=') {
        if (calc_len > 0) {
            calc_result = calc_eval(calc_expr);
            calc_showing_result = 1;
        }
        return;
    }
    if (calc_len >= 30) return;
    if (calc_showing_result) {
        calc_len = 0;
        calc_showing_result = 0;
    }
    calc_expr[calc_len++] = k;
    calc_expr[calc_len] = 0;
}

static void calc_click(window_t *w, int lx, int ly, int btn) {
    (void)w; (void)btn;
    int c = (lx - CALC_BX) / CALC_STEP_X;
    int r = (ly - CALC_BY) / CALC_STEP_Y;
    if (r < 0 || r > 4 || c < 0 || c > 3) return;
    if (r == 4) { calc_press('='); return; }
    const char *lbl = calc_labels[r][c];
    if (lbl) calc_press(lbl[0]);
}

static void calc_key(window_t *w, char c) {
    (void)w;
    if ((c >= '0' && c <= '9') || c == '.' || c == '+' || c == '-' ||
        c == '*' || c == '/') {
        calc_press(c);
    } else if (c == 'x' || c == 'X') {
        calc_press('*');
    } else if (c == '\n' || c == '=') {
        calc_press('=');
    } else if (c == '\b') {
        if (calc_len > 0 && !calc_showing_result) { calc_len--; calc_expr[calc_len] = 0; }
    } else if (c == 'c' || c == 'C') {
        calc_press('C');
    }
}

static window_t win_calculator = {
    .x = 160, .y = 120, .w = 236, .h = 226,
    .title = "Calculator",
    .bg = RGB(240, 240, 240), .fg = C_BLACK,
    .border = RGB(50, 50, 70),
    .titlebar = RGB(70, 120, 200), .title_fg = C_WHITE,
    .on_draw = calc_draw,
    .on_click = calc_click,
    .on_key = calc_key,
};

/* ---------- Terminal ---------- */

#define TERM_COLS 44
#define TERM_ROWS 22
#define TERM_TX 10
#define TERM_TY 28
#define TERM_MAXLINES 256

static char term_lines[TERM_MAXLINES][TERM_COLS + 1];
static int term_count = 0;
static char term_input[TERM_COLS];
static int term_inlen = 0;

static void term_push(const char *s) {
    if (term_count >= TERM_MAXLINES) {
        for (int i = 1; i < TERM_MAXLINES; i++)
            for (int j = 0; j <= TERM_COLS; j++)
                term_lines[i - 1][j] = term_lines[i][j];
        term_count--;
    }
    int i = 0;
    while (s[i] && i < TERM_COLS) { term_lines[term_count][i] = s[i]; i++; }
    term_lines[term_count][i] = 0;
    term_count++;
}

static uint8_t cmos_read(uint8_t reg) {
    __asm__ volatile ("outb %0, %1" : : "a"(reg), "Nd"((uint16_t)0x70));
    uint8_t v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"((uint16_t)0x71));
    return v;
}

static int bcd(int v) { return (v & 0x0F) + (v >> 4) * 10; }

static void term_time(char *out) {
    int h = bcd(cmos_read(0x04));
    int m = bcd(cmos_read(0x02));
    int s = bcd(cmos_read(0x00));
    int i = 0;
    out[i++] = '0' + h / 10; out[i++] = '0' + h % 10; out[i++] = ':';
    out[i++] = '0' + m / 10; out[i++] = '0' + m % 10; out[i++] = ':';
    out[i++] = '0' + s / 10; out[i++] = '0' + s % 10; out[i] = 0;
}

static int cmd_is(const char *cmd, const char *s) {
    int i = 0;
    while (cmd[i] && cmd[i] == s[i]) i++;
    return cmd[i] == 0 && s[i] == 0;
}

static void term_run(void) {
    char buf[TERM_COLS + 1];
    term_input[term_inlen] = 0;

    int i = 0;
    buf[i++] = '>';
    buf[i++] = ' ';
    for (int j = 0; j < term_inlen && i < TERM_COLS; j++) buf[i++] = term_input[j];
    buf[i] = 0;
    term_push(buf);

    if (term_inlen == 0) return;

    if (cmd_is(term_input, "help")) {
        term_push("help   - this list");
        term_push("ver    - version");
        term_push("time   - read RTC clock");
        term_push("echo X - print X");
        term_push("clear  - clear screen");
        term_push("halt   - stop the OS");
    } else if (cmd_is(term_input, "ver")) {
        term_push("MiniOS 0.3 (vibecoded)");
    } else if (cmd_is(term_input, "time")) {
        char t[16];
        term_time(t);
        term_push("RTC: ");
        term_push(t);
    } else if (term_input[0] == 'e' && term_input[1] == 'c' &&
               term_input[2] == 'h' && term_input[3] == 'o' &&
               term_input[4] == ' ') {
        term_push(term_input + 5);
    } else if (cmd_is(term_input, "clear")) {
        term_count = 0;
    } else if (cmd_is(term_input, "halt")) {
        desktop.running = 0;
    } else {
        term_push("unknown command, try 'help'");
    }
    term_inlen = 0;
}

static void term_draw(window_t *w) {
    int rows = TERM_ROWS - 2;
    int first = term_count > rows ? term_count - rows : 0;
    for (int r = 0; r < term_count - first; r++)
        gfx_text(w->x + TERM_TX, w->y + TERM_TY + r * 8,
                 term_lines[first + r], RGB(160, 240, 160), RGB(12, 16, 20));

    int base = w->y + TERM_TY + rows * 8;
    gfx_text(w->x + TERM_TX, base, ">", RGB(160, 240, 160), RGB(12, 16, 20));
    for (int j = 0; j < term_inlen; j++)
        gfx_putchar(w->x + TERM_TX + (2 + j) * 8, base, term_input[j],
                    RGB(160, 240, 160), RGB(12, 16, 20));
    gfx_fillrect(w->x + TERM_TX + (2 + term_inlen) * 8, base, 1, 8, RGB(160, 240, 160));
}

static void term_key(window_t *w, char c) {
    (void)w;
    if (c == '\n') { term_run(); return; }
    if (c == '\b') { if (term_inlen > 0) term_inlen--; return; }
    if (c < 32 || c > 126) return;
    if (term_inlen < TERM_COLS - 4) term_input[term_inlen++] = c;
}

static window_t win_terminal = {
    .x = 100, .y = 80, .w = 380, .h = 220,
    .title = "Terminal",
    .bg = RGB(12, 16, 20), .fg = RGB(160, 240, 160),
    .border = RGB(50, 70, 60),
    .titlebar = RGB(40, 60, 50), .title_fg = C_WHITE,
    .on_draw = term_draw,
    .on_key = term_key,
};

/* ---------- File Manager (placeholder) ---------- */

static void placeholder_draw(window_t *w) {
    gfx_text(w->x + 12, w->y + 40, "Coming soon!", w->fg, w->bg);
}

static window_t win_file_manager = {
    .x = 190, .y = 140, .w = 300, .h = 200,
    .title = "File Manager",
    .bg = RGB(240, 240, 240), .fg = C_BLACK,
    .border = RGB(50, 50, 70),
    .titlebar = RGB(70, 120, 200), .title_fg = C_WHITE,
    .on_draw = placeholder_draw,
};

/* ---------- launch ---------- */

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

    term_push("MiniOS terminal 0.3");
    term_push("type 'help' and press Enter");
    term_push("");

    desktop_step();          /* запомнить стартовую позицию курсора (фикс ghost-курсора) */
    desktop_render();

    while (desktop.running) {
        int had_input = 0;

        char key = keyboard_poll();

        if (key) {
            desktop_key(key);
            had_input = 1;
        }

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
