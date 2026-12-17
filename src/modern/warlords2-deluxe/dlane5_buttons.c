#include "dlane5_ui.h"

/* The view starts with eleven words, then packed 33-byte button records. */
static int16_t field(const uint8_t *p)
{
    int16_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

static uint8_t *buttons(uint32_t *table, uint8_t *view)
{
    *table = 0x3e970016UL;
    return view + 22;
}

static int active(const uint8_t *b)
{
    int16_t state = field(b + 14);
    return state != 2 && state != -1 && state != 10;
}

static int contains(const uint8_t *b, int16_t x, int16_t y)
{
    int16_t left = field(b + 2), top = field(b + 4);
    return left <= x && (int16_t)(left + field(b + 6)) > x &&
           top <= y && (int16_t)(top + field(b + 8)) > y;
}

void w2d_markButtonsInRect(int16_t left, int16_t top, int16_t right, int16_t bottom, uint32_t *table, uint8_t *view, uint8_t *dirty)
{
    uint8_t *b = buttons(table, view);
    int i;
    for (i = 0; i < field(view + 2); ++i, b += 33) {
        int16_t x = field(b + 2), y = field(b + 4);
        if (x >= (int16_t)(left - field(b + 6)) && y >= (int16_t)(top - field(b + 8)) &&
            x <= right && y <= bottom)
            b[19] = 1;
    }
    *dirty = 1;
}

void w2d_refreshButtons(uint32_t *table, uint8_t *view, uint8_t *dirty)
{
    int16_t i;
    uint8_t *b;
    if (!*dirty)
        return;
    b = buttons(table, view);
    for (i = 0; i < field(view + 2); ++i, b += 33) {
        if (b[19]) {
            W2D_CALL(w2d_l5_drawButton)(i);
            b[19] = 0;
        }
    }
}

int16_t w2d_getActiveButtonAt(int16_t x, int16_t y, uint32_t *table, uint8_t *view)
{
    const uint8_t *b = buttons(table, view);
    int i;
    for (i = 0; i < field(view + 2); ++i, b += 33)
        if (active(b) && contains(b, x, y))
            return field(b);
    return 0;
}

int16_t w2d_xGetButtonAt(int16_t x, int16_t y, uint32_t *table, uint8_t *view)
{
    const uint8_t *b = buttons(table, view);
    int i;
    for (i = 0; i < field(view + 2); ++i, b += 33)
        if (field(b + 14) != -1 && contains(b, x, y))
            return field(b);
    return 0;
}

int16_t w2d_buttonIndex(int16_t id, uint32_t *table, uint8_t *view)
{
    const uint8_t *b = buttons(table, view);
    int16_t i;
    for (i = 0; i < field(view + 2); ++i, b += 33)
        if (field(b) == id)
            return i;
    return -1;
}

int16_t w2d_buttonBounds(int16_t id, int16_t *left, int16_t *top, int16_t *right, int16_t *bottom, uint32_t *table, uint8_t *view)
{
    int16_t i = w2d_buttonIndex(id, table, view);
    const uint8_t *b;
    if (i < 0)
        return 0;
    b = view + 22 + i * 33;
    *left = field(b + 2);
    *top = field(b + 4);
    *right = (int16_t)(*left + field(b + 6) - 1);
    *bottom = (int16_t)(*top + field(b + 8) - 1);
    return 1;
}

int16_t w2d_eraseButton(int16_t id, uint32_t *table, uint8_t *view, int16_t *depth)
{
    int16_t left, top, right, bottom;
    W2D_CALL(w2d_l5_setButton)(id, -1);
    if (!w2d_buttonBounds(id, &left, &top, &right, &bottom, table, view))
        return 0;
    if (*depth > 0)
        W2D_CALL(w2d_l5_dialogRect)(left, top, right, bottom);
    else
        W2D_CALL(w2d_l5_screenRect)(left, top, right, bottom);
    return 1;
}

int16_t w2d_buttonForShortcut(int16_t key, uint32_t *table, uint8_t *view)
{
    const uint8_t *b = buttons(table, view);
    int i;
    for (i = 0; i < field(view + 2); ++i, b += 33)
        if (field(b + 20) == key && active(b))
            return field(b);
    return -1;
}

void w2d_setButtonFaceColors(int16_t a, int16_t b, int16_t c, int16_t *colors)
{
    colors[0] = a;
    colors[1] = b;
    colors[2] = c;
}

void w2d_setPressedButtonFaceColors(int16_t a, int16_t b, int16_t c, int16_t *colors)
{
    colors[0] = a;
    colors[1] = b;
    colors[2] = c;
}

void w2d_setButtonTextColors(int16_t a, int16_t b, int16_t c, int16_t *colors)
{
    colors[0] = a;
    colors[1] = b;
    colors[2] = c;
}

void w2d_setPressedButtonTextColors(int16_t a, int16_t b, int16_t c, int16_t *colors)
{
    colors[0] = a;
    colors[1] = b;
    colors[2] = c;
}

void w2d_setButtonFont(int16_t font, int16_t style, int16_t *settings)
{
    settings[0] = font;
    settings[1] = style;
}

void w2d_setCheckboxFont(int16_t font, int16_t style, int16_t face, int16_t edge, int16_t shade, int16_t *colors)
{
    colors[3] = font;
    colors[4] = style;
    colors[0] = face;
    colors[1] = edge;
    colors[2] = shade;
}

int16_t w2d_xGetCheckbox(int16_t id, uint32_t *table, uint8_t *view)
{
    int16_t i = w2d_buttonIndex(id, table, view);
    if (i < 0)
        return 0;
    return view[22 + 33 * i + 32] >> 7;
}

void w2d_updateButtonGroup(int16_t id, int16_t value, uint32_t *table, uint8_t *view)
{
    int16_t i = w2d_buttonIndex(id, table, view);
    uint8_t *b, group;
    int j;
    if (i < 0)
        return;
    b = view + 22 + i * 33;
    group = b[32] & 63;
    if (!group)
        return;
    if (!(b[32] & 64)) {
        b[32] ^= 128;
    } else {
        if ((b[32] >> 7) == value)
            return;
        for (j = 0; j < field(view + 2); ++j) {
            uint8_t *other = view + 22 + j * 33;
            if (j != i && (other[32] & 63) == group && (other[32] & 128)) {
                other[32] &= 127;
                other[19] = 1;
            }
        }
        b[32] = (uint8_t)((b[32] & 127) | ((value & 1) << 7));
    }
    b[19] = 1;
}
