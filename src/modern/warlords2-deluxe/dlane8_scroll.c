#include "dlane8_ui.h"

int16_t w2d_scrollbarIndex(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (lane8Word(items + 89 * i) == id) return i;
    return -1;
}

void w2d_markScrollbar(int16_t id, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    if (i >= 0) {
        items[89 * i + 85] = 1;
        *dirty = 1;
    }
}

void w2d_markAllScrollbars(int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i)
        items[89 * i + 85] = 1;
    *dirty = 1;
}

void w2d_markScrollbarsInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 89 * i;
        int16_t left = lane8Word(p + 4), top = lane8Word(p + 6);
        int width = lane8Word(p + 8);
        int height = lane8Word(p + 10);
        if ((int16_t)(x - width) <= left && (int16_t)(y - height) <= top &&
            left <= right && top <= bottom)
            p[85] = 1;
    }
    *dirty = 1;
}

int16_t w2d_refreshScrollbars(int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 89 * i;
        if (p[85]) {
            W2D_CALL(w2d_l8_drawScrollbar)(i);
            p[85] = 0;
        } else if (!p[84]) continue;
        p[84] = 0;
    }
    return 0;
}

void w2d_xEnableScrollbar(int16_t id, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    if (i >= 0 && items[89 * i + 88]) {
        items[89 * i + 88] = 0;
        items[89 * i + 85] = 1;
        *dirty = 1;
    }
}

void w2d_xDisableScrollbar(int16_t id, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    if (i >= 0 && !items[89 * i + 88]) {
        items[89 * i + 88] = 1;
        items[89 * i + 85] = 1;
        *dirty = 1;
    }
}

void w2d_xSetScrollbarPage(int16_t id, int16_t page, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    if (i >= 0) items[89 * i + 41] = (uint8_t)page;
}

int16_t w2d_xGetScrollbar(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    return i < 0 ? 0 : lane8Word(items + 89 * i + 74);
}
