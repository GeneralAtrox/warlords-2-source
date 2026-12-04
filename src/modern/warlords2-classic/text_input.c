#include "text_input.h"
#include <string.h>

enum { LINE_MAX = 50, BLINK_TICKS = 10 };

/* The picture without the mouse cursor: 7b41:03a6 hides it (229d:0792)
 * until the line is done. Otherwise as w2c_uiNextEvent: the UI tick (script
 * shots) after each present, the end of a headless run, 5 ms per idle pass. */
static W2EventType next_event(W2cUi *ui, W2Event *e)
{
    memcpy(w2_screenPixels(ui->screen), ui->scene, sizeof(ui->scene));
    w2_screenPresent(ui->screen);
    ui->dirty = 1;
    if (ui->tick) ui->tick(ui->tick_context, ui);
    W2EventType type = w2_screenNextEvent(ui->screen, e);
    if (type != W2_EVENT_NONE) return type;
    double now = w2_screenMillis(ui->screen);
    if (w2_screenHeadless(ui->screen) && now >= ui->stop_ms) return W2_EVENT_CLOSED;
    w2_screenWaitUntil(ui->screen, now + 5);
    return W2_EVENT_NONE;
}

/* 7ec3:020d: the next key, or 0 once the wait has run its time (about half
 * a second: ten BIOS ticks of 54.9 ms); -1 if the window closed. Del counts
 * as Esc. Mouse events are used up. */
static int wait_key(W2cUi *ui)
{
    double until = w2_screenMillis(ui->screen) + BLINK_TICKS * 54.9254;
    W2Event e;
    for (;;) {
        W2EventType type = next_event(ui, &e);
        if (type == W2_EVENT_CLOSED) return -1;
        if (type == W2_EVENT_KEY) return e.key == 0x153 ? 27 : e.key;
        if (w2_screenMillis(ui->screen) >= until) return 0;
    }
}

/* The field's inside filled with colour 3 and the line on it. */
static void show(W2cUi *ui, int x, int y, int w, int h, const char *line)
{
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    w2c_uiFill(ui, x + 1, y + 1, w - 2, h - 2, 3);
    w2c_uiText(ui, font, x + 3, y + 2, line);
}

int w2c_textInput(W2cUi *ui, int x, int y, int w, int h, char *text, int max_chars, int max_width)
{
    char line[LINE_MAX + 1] = "";  /* DS 0x2396: the field starts empty */
    int n = 0, blink = 0;
    show(ui, x, y, w, h, line);
    for (;;) {
        blink ^= 1;
        int key = wait_key(ui);
        if (key < 0) return 0;
        if (key == 13 || key == 27) {
            if (key == 27) {
                strncpy(line, text, LINE_MAX);
                line[LINE_MAX] = 0;
            }
            strcpy(text, line);
            show(ui, x, y, w, h, text);
            return 1;
        }
        if (key == 8) {
            if (n > 0) {
                line[--n] = 0;
                show(ui, x, y, w, h, line);
            }
        } else if (key >= 0x20 && key <= 0x7a) {
            blink = 0;
            W2cFont *font = &ui->fonts[W2C_FONT_CHANCE17];
            if (n < max_chars - 1 && n < LINE_MAX && w2c_textWidth(font, line, n) < max_width) {
                line[n++] = (char)key;
                line[n] = 0;
                show(ui, x, y, w, h, line);
            }
        }
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, blink ? 9 : 15, 0, 3);
        w2c_uiText(ui, font, x + w2c_textWidth(font, line, n) + 5, y + 2, "`");  /* DS 0x2397 */
    }
}
