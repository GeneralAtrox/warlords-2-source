#include "dlane5_ui.h"

static int16_t fontWord(const uint8_t *p)
{
    int16_t n;
    memcpy(&n, p, 2);
    return n;
}

void w2d_xStringL(int16_t x, int16_t y, uint32_t text, int16_t *style)
{
    W2D_CALL(w2d_l5_screenText)(style[0], x, y, text, style[1], style[2], style[3], style[4], 0);
}

void w2d_xStringC(int16_t x, int16_t y, uint32_t text, int16_t *style)
{
    W2D_CALL(w2d_l5_screenText)(style[0], x, y, text, style[1], style[2], style[3], style[4], 1);
}

void w2d_xStringR(int16_t x, int16_t y, uint32_t text, int16_t *style)
{
    W2D_CALL(w2d_l5_screenText)(style[0], x, y, text, style[1], style[2], style[3], style[4], 2);
}

void w2d_xStringLBM(int16_t bitmap, int16_t x, int16_t y, uint32_t text, int16_t *style)
{
    W2D_CALL(w2d_l5_bitmapText)(bitmap, style[0], x, y, text, style[1], style[2], style[3], style[4], 0);
}

void w2d_xStringCBM(int16_t bitmap, int16_t x, int16_t y, uint32_t text, int16_t *style)
{
    W2D_CALL(w2d_l5_bitmapText)(bitmap, style[0], x, y, text, style[1], style[2], style[3], style[4], 1);
}

void w2d_xStringRBM(int16_t bitmap, int16_t x, int16_t y, uint32_t text, int16_t *style)
{
    W2D_CALL(w2d_l5_bitmapText)(bitmap, style[0], x, y, text, style[1], style[2], style[3], style[4], 2);
}

void w2d_xSetFont(int16_t font, int16_t face, int16_t edge, int16_t shade, int16_t flags, int16_t *style)
{
    if (font >= 0)
        style[0] = font;
    if (face >= 0)
        style[1] = face;
    if (edge >= 0) {
        style[2] = edge;
        style[3] = shade;
    }
    if (flags >= 0)
        style[4] = flags;
}

int16_t w2d_xStringHeight(uint32_t text, const uint8_t *font)
{
    (void)text;
    return (int8_t)font[34];
}

int16_t w2d_xStringLength(const uint8_t *text, const uint8_t *font)
{
    int16_t pen = 0, extent = 0;
    size_t i;
    for (i = 0; text[i]; ++i) {
        int ch = (int8_t)text[i];
        if (ch == '~') {
            ch = (int8_t)text[++i];
            if (!ch)
                break;
            if (ch == 'T') {
                pen = (int16_t)(pen + 16);
                continue;
            }
            if (ch == 'C') {
                if (!text[++i] || !text[++i] || !text[++i])
                    break;
                continue;
            }
        }
        if (ch == ' ') {
            pen = (int16_t)(pen + fontWord(font + 0x53f));
            if ((uint16_t)pen >= (uint16_t)extent)
                extent = pen;
        } else {
            int bearing = (int8_t)font[0x223 + ch];
            int16_t end;
            if (bearing > extent)
                bearing = extent;
            end = (int16_t)(pen + (int8_t)font[0x23 + ch] - bearing);
            if (end >= extent)
                extent = end;
            pen = (int16_t)(pen + (int8_t)font[0x123 + ch] - bearing);
        }
        if (i) {
            pen = (int16_t)(pen + fontWord(font + 0x53d));
            if (extent < pen)
                extent = pen;
        }
    }
    return pen > extent ? pen : extent;
}

int16_t w2d_xStringLengthId(uint32_t text, int16_t id, int16_t *current, uint32_t *address)
{
    if (id == -1)
        id = *current;
    if (!W2D_CALL(w2d_l5_fontData)(7, id, 0))
        return 18;
    return W2D_CALL(w2d_l5_length)(text, *address);
}

int16_t w2d_xStringHeightId(uint32_t text, int16_t id, int16_t *current, uint32_t *address)
{
    if (id == -1)
        id = *current;
    if (!W2D_CALL(w2d_l5_fontData)(7, id, 0))
        return 18;
    return W2D_CALL(w2d_l5_height)(text, *address);
}

void w2d_applyPendingFontMode(uint8_t *pending)
{
    if ((int8_t)*pending >= 0) {
        W2D_CALL(w2d_l5_mode)(*pending, -2);
        *pending = 255;
    }
}

void w2d_setFontMode(uint8_t mode, int16_t color, uint8_t *active, uint8_t *pending, int16_t *fallback, int16_t *handle, uint8_t *ready)
{
    uint8_t old = *active;
    if (color >= 0)
        *fallback = color;
    if (!*ready) {
        *pending = mode;
        return;
    }
    *active = mode;
    if (old == mode)
        return;
    if (mode == 1) {
        if (color == -1) {
            int16_t best = 1000, index = 1, i;
            for (i = 1; i < 224; ++i) {
                int16_t r = 0, g = 0, b = 0, total;
                W2D_CALL(w2d_l5_palette)(i, &r, &g, &b);
                total = (int16_t)(r + g + b);
                if (total < best) {
                    index = i;
                    best = total;
                }
            }
            *fallback = index;
        }
        if (!*handle) {
            *handle = W2D_CALL(w2d_l5_allocText)(0x4000);
            if (!*handle)
                *active = old;
        }
    } else if (*handle) {
        W2D_CALL(w2d_l5_freeText)(*handle);
        *handle = 0;
    }
}
