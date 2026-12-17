#include "dlane24_strat.h"

int16_t l24_stripTop(int16_t strip)
{
    return (int16_t)(strip == 0 ? L24_STRIP_0 : strip == 1 ? L24_STRIP_1 : L24_STRIP_2);
}

int l24_inStrip(int16_t strip, int16_t y)
{
    if (strip == 0)
        return y < L24_END_0;
    return strip == 1 ? y >= L24_STRIP_1 && y <= L24_END_1 : y >= L24_STRIP_2;
}

void l24_stratIcon(int solid, const uint8_t *cell, int16_t x, int16_t y)
{
    for (int16_t k = 0; k < L24_STRIPS; ++k) {
        if (!l24_inStrip(k, y))
            continue;
        const int16_t sx = l24_rd16(cell, 0), sy = l24_rd16(cell, 2), w = l24_rd16(cell, 4), h = l24_rd16(cell, 6);
        const int16_t to = (int16_t)(L24_SHOWN + k), row = (int16_t)(y - l24_stripTop(k));
        if (solid)
            W2D_CALL(w2d_l24_blit)(L24_MAP_PICTURES, sx, sy, w, h, to, x, row);
        else
            W2D_CALL(w2d_l24_trans)(L24_MAP_PICTURES, sx, sy, w, h, to, x, row);
    }
}

void l24_stratShield(int16_t side, int16_t pattern, int16_t x, int16_t y)
{
    for (int16_t k = 0; k < L24_STRIPS; ++k) {
        if (l24_inStrip(k, y))
            W2D_CALL(w2d_l24_drawBanner)(side, pattern, (int16_t)(L24_SHOWN + k), x, (int16_t)(y - l24_stripTop(k)));
    }
}

void l24_stratLine(int16_t strip, int16_t x, int16_t y, int16_t x2, int16_t y2)
{
    const int16_t top = l24_stripTop(strip);
    W2D_CALL(w2d_l24_line)((int16_t)(L24_SHOWN + strip), x, (int16_t)(y - top), x2, (int16_t)(y2 - top));
}

static void white_line(int16_t strip, int16_t x, int16_t y, int16_t x2, int16_t y2)
{
    W2D_CALL(w2d_l24_setColor)(L24_WHITE);
    l24_stratLine(strip, x, y, x2, y2);
}

void l24_stratBox(int16_t y, int16_t left, int16_t top, int16_t right, int16_t bottom)
{
    for (int16_t k = 0; k < L24_STRIPS; ++k) {
        if (!l24_inStrip(k, y))
            continue;
        white_line(k, left, top, right, top);
        white_line(k, left, bottom, right, bottom);
        white_line(k, left, top, left, bottom);
        white_line(k, right, top, right, bottom);
    }
}

void l24_stratToScreen(int16_t x, int16_t y)
{
    W2D_CALL(w2d_l24_blitScreen)(L24_SHOWN, 0, 0, L24_STRIP_W, 0x64, x, y);
    W2D_CALL(w2d_l24_blitScreen)(L24_SHOWN + 1, 0, 0xe, L24_STRIP_W, 0x64, x, (int16_t)(y + 0x64));
    W2D_CALL(w2d_l24_blitScreen)(L24_SHOWN + 2, 0, 0xe, L24_STRIP_W, 0x70, x, (int16_t)(y + 0xc8));
}

/* The map's place on the main screen; the box that shows the view on it is taken off while it is drawn. */
void l24_stratToMain(const uint8_t *box)
{
    const uint8_t shown = *box;
    if (shown)
        W2D_CALL(w2d_l24_eraseBox)();
    l24_stratToScreen(L24_MAIN_X, L24_MAIN_Y);
    if (shown)
        W2D_CALL(w2d_l24_showBox)();
}
