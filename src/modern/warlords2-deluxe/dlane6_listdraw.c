#include "dlane6_ui.h"
static void drawListRow(int16_t *p, int16_t line, uint8_t *text, int selected, int erase)
{
    int16_t y = (int16_t)(p[9] + p[10] * line);
    int color = selected ? 15 : 12;
    if (erase || selected) {
        W2D_CALL(w2d_l6_setColor)(p[selected ? 6 : 5]);
        W2D_CALL(w2d_l6_fill)(p[1], (int16_t)(y - 1), (int16_t)(p[1] + p[3] - 1),
                              (int16_t)(y - 1 + p[10]));
    }
    W2D_CALL(w2d_l6_font)(p[11], p[color], p[color + 1], p[color + 2], p[18]);
    W2D_CALL(w2d_l6_left)(p[8], y, text);
}

int16_t w2d_drawListbox(int16_t index, int16_t *boxes, uint8_t *text)
{
    int16_t *p = &boxes[30 * index];
    int16_t i;
    W2D_CALL(w2d_l6_setColor)(p[5]);
    W2D_CALL(w2d_l6_fill)(p[1], p[2], (int16_t)(p[1] + p[3] - 1), (int16_t)(p[2] + p[4] - 1));
    for (i = 0; i < p[7] && (int16_t)(p[21] + i) < p[25] && p[21] >= 0; ++i) {
        int16_t row = (int16_t)(p[21] + i);
        W2D_CALL(w2d_l6_getRow)(p[0], row, text);
        drawListRow(p, i, text, row == p[23], 0);
    }
    p[26] = p[23];
    return 0;
}

int16_t w2d_redrawListboxSelection(int16_t index, int16_t *boxes, uint8_t *text)
{
    int16_t *p = &boxes[30 * index];
    int16_t old = (int16_t)(p[26] - p[21]);
    int16_t current;
    W2D_CALL(w2d_l6_getRow)(p[0], p[26], text);
    if (old >= 0 && old < p[24]) drawListRow(p, old, text, 0, 1);
    current = (int16_t)(p[23] - p[21]);
    W2D_CALL(w2d_l6_getRow)(p[0], p[23], text);
    if (current >= 0 && current < p[24]) drawListRow(p, current, text, 1, 1);
    p[26] = p[23];
    return 0;
}

int16_t w2d_listboxMouseDown(int16_t x, int16_t y, int16_t *count, int16_t *boxes, uint32_t *last, uint8_t *mods, int16_t *event)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &boxes[30 * i];
        int16_t row, previous, pos;
        uint32_t now;
        if (x < p[1] || x > (int16_t)(p[1] + p[3] - 1) ||
            y < p[9] || y > (int16_t)(p[9] + p[24] * p[10] - 1)) continue;
        row = p[10] ? (int16_t)((int16_t)(y - p[9]) / p[10]) : 0;
        if (row >= p[24]) return 0;
        pos = (int16_t)(p[21] + row);
        previous = p[23];
        W2D_CALL(w2d_l6_select)(p[0], pos);
        W2D_CALL(w2d_l6_refresh)();
        now = W2D_CALL(w2d_l6_tick)();
        event[0] = pos == previous && (int32_t)now < (int32_t)(*last + 5) ? 17 : 16;
        event[1] = p[0];
        event[2] = p[0] < 0 ? -1 : 0;
        event[3] = p[23];
        event[4] = p[23] < 0 ? -1 : 0;
        memcpy(&event[5], &now, 4);
        event[9] = w2d_keyModifiers(*mods);
        W2D_CALL(w2d_l6_event)(event);
        *last = now;
        return 1;
    }
    return 0;
}

