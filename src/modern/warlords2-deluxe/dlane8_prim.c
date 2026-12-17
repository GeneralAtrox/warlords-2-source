#include "dlane8_ui.h"

void w2d_invalidatePrimitives(int16_t *count, uint8_t *items)
{
    int i;
    for (i = 0; i < *count; ++i)
        items[17 * i + 14] = 1;
}

void w2d_markAllPrimitives(int16_t *count, uint8_t *items, uint8_t *dirty)
{
    w2d_invalidatePrimitives(count, items);
    *dirty = 1;
}

void w2d_markPrimitivesInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 17 * i;
        int16_t left = lane8Word(p + 2), top = lane8Word(p + 4);
        int width = lane8Word(p + 6) - left + 1;
        int height = lane8Word(p + 8) - top + 1;
        if ((int16_t)(x - width) <= left && (int16_t)(y - height) <= top &&
            left <= right && top <= bottom)
            p[14] = 1;
    }
    *dirty = 1;
}

int16_t w2d_refreshPrimitives(int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 17 * i;
        if (p[14]) {
            W2D_CALL(w2d_l8_drawPrimitive)(i);
            p[14] = 0;
        }
    }
    return 0;
}

void w2d_drawPrimitive(int16_t index, uint8_t *items)
{
    uint8_t *p = items + 17 * index;
    int16_t kind = lane8Word(p);
    int16_t x = lane8Word(p + 2), y = lane8Word(p + 4);
    int16_t right = lane8Word(p + 6), bottom = lane8Word(p + 8);
    if (kind == 4) {
        W2D_CALL(w2d_l8_shadow)(x, y, right, bottom, lane8Word(p + 10), lane8Word(p + 12));
    } else if (kind >= 1 && kind <= 3) {
        W2D_CALL(w2d_l8_color)(lane8Word(p + 10));
        if (kind == 1) W2D_CALL(w2d_l8_line)(x, y, right, bottom);
        else if (kind == 2) W2D_CALL(w2d_l8_outline)(x, y, right, bottom);
        else W2D_CALL(w2d_l8_fillRect)(x, y, right, bottom);
    }
}
