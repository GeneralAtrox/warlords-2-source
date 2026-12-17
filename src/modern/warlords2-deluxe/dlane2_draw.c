#include "dlane2.h"
#include <string.h>

static int16_t word(const uint8_t *data, int at)
{
    int16_t v;
    memcpy(&v, data + at, sizeof v);
    return v;
}

static void checkBox(int16_t x, int16_t y, int16_t r, int16_t b,
                     int16_t color, int checked)
{
    W2D_CALL(w2d_l2_color)(color);
    W2D_CALL(w2d_l2_outline)(x, y, r, b);
    if (checked) {
        W2D_CALL(w2d_l2_line)(x, y, r, b);
        W2D_CALL(w2d_l2_line)(x, b, r, y);
    }
}

void w2d_drawViewButton(int16_t index, uint8_t *table, const uint8_t *view, const uint8_t *style, const uint8_t *depth)
{
    const uint8_t *row = view + 22 + 33 * index;
    uint32_t base = 0x3e970016UL;
    uint32_t text = base + (uint32_t)(33 * index + 22);
    uint16_t state = (uint16_t)word(row, 14);
    int16_t x = word(row, 2), y = word(row, 4);
    int16_t w = word(row, 6), h = word(row, 8);
    memcpy(table, &base, sizeof base);
    if (state == 0xffff)
        return;
    if (state == 10)
        state = 1;
    if (!row[22]) {
        int16_t sy = (int16_t)(word(row, 12) + state * h);
        if (row[18])
            W2D_CALL(w2d_l2_transparent)(word(row, 16), word(row, 10), sy, w, h, x, y);
        else
            W2D_CALL(w2d_l2_opaque)(word(row, 16), word(row, 10), sy, w, h, x, y);
    } else if (row[32] & 63) {
        int16_t font = word(style, 34), flags = word(style, 36);
        int16_t height = W2D_CALL(w2d_l2_labelHeight)(0x457334c8UL, font);
        int16_t r = (int16_t)(x + height - 1), b = (int16_t)(y + height - 1);
        int checked = row[32] & 128;
        if (word(depth, 0))
            W2D_CALL(w2d_l2_dialogBox)(x, y, r, b);
        else
            W2D_CALL(w2d_l2_screenBox)(x, y, r, b);
        if (flags & 2)
            checkBox(x, y, (int16_t)(r - 1), (int16_t)(b - 1), word(style, 30), checked);
        checkBox((int16_t)(x + 1), (int16_t)(y + 1), r, b, word(style, 28), checked);
        W2D_CALL(w2d_l2_label)(font, (int16_t)(x + height + 7), y, text, word(style, 28),
                    word(style, 30), word(style, 32), flags, 0);
    } else if (state < 4) {
        int16_t r = (int16_t)(x + w - 1), b = (int16_t)(y + h - 1);
        int16_t center = (int16_t)((int16_t)(x + r) / 2);
        int face = state == 1 ? 12 : 0;
        int ink = state == 1 || state == 3 ? 12 : 0;
        int16_t fg = word(style, ink), bg = word(style, ink + 2);
        int16_t edge = word(style, ink + 4), flags = word(style, 26);
        W2D_CALL(w2d_l2_color)(word(style, face + 8));
        W2D_CALL(w2d_l2_solid)((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(r - 1), (int16_t)(b - 1));
        W2D_CALL(w2d_l2_bevel)(x, y, r, b, word(style, state == 2 ? 10 : face + 6), word(style, face + 10));
        if (state == 2) {
            fg = bg;
            edge = bg;
            flags = 0;
        }
        W2D_CALL(w2d_l2_label)(word(style, 24), (int16_t)(center + (state == 1)),
                    (int16_t)(y + 3 + (state == 1)), text, fg, bg, edge, flags, 1);
    }
}
