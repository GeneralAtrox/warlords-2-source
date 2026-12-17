#include "dlane8_ui.h"

int16_t w2d_labelIndex(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (lane8Word(items + 86 * i) == id) return i;
    return -1;
}

void w2d_markLabel(int16_t id, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_labelIndex(id, count, items);
    if (i >= 0) {
        items[86 * i + 7] = 1;
        *dirty = 1;
    }
}

void w2d_markAllLabels(int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i)
        items[86 * i + 7] = 1;
    *dirty = 1;
}

void w2d_markLabelsInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 86 * i;
        int16_t left = lane8Word(p + 8), top = lane8Word(p + 10);
        int width = lane8Word(p + 12) - left + 1;
        int height = lane8Word(p + 14) - top + 1;
        if ((int16_t)(x - width) <= left && (int16_t)(y - height) <= top &&
            left <= right && top <= bottom)
            p[7] = 1;
    }
    *dirty = 1;
}

int16_t w2d_refreshLabels(int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 86 * i;
        if (p[7]) {
            W2D_CALL(w2d_l8_drawLabel)(i);
            p[7] = 0;
        }
    }
    return 0;
}

int16_t w2d_strvIndex(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (lane8Word(items + 86 * i) == id) return i;
    return -1;
}

void w2d_markStrv(int16_t id, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_strvIndex(id, count, items);
    if (i >= 0) {
        items[86 * i + 7] = 1;
        *dirty = 1;
    }
}

void w2d_markAllStrvs(int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i)
        items[86 * i + 7] = 1;
    *dirty = 1;
}

void w2d_markStrvsInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 86 * i;
        int16_t left = lane8Word(p + 8), top = lane8Word(p + 10);
        int width = lane8Word(p + 12) - left + 1;
        int height = lane8Word(p + 14) - top + 1;
        if ((int16_t)(x - width) <= left && (int16_t)(y - height) <= top &&
            left <= right && top <= bottom)
            p[7] = 1;
    }
    *dirty = 1;
}

int16_t w2d_refreshStrvs(int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 86 * i;
        if (p[7]) {
            W2D_CALL(w2d_l8_drawStrv)(i);
            p[7] = 0;
        }
    }
    return 0;
}

void w2d_initLabels(int16_t *count, uint8_t *items)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 86 * i;
        int x = lane8Word(p + 2), y = lane8Word(p + 4);
        int width, height, left, right;
        p[7] = 1;
        width = W2D_CALL(w2d_l8_width)(p + 26, lane8Word(p + 16));
        height = W2D_CALL(w2d_l8_height)(p + 26, lane8Word(p + 16));
        if (p[6] == 0) {
            left = x;
            right = x + width;
        } else if (p[6] == 1) {
            left = x - width / 2;
            right = x + width / 2;
        } else if (p[6] == 2) {
            left = x - width;
            right = x;
        } else continue;
        lane8Store(p + 8, (int16_t)(left - 1));
        lane8Store(p + 10, (int16_t)(y - 1));
        lane8Store(p + 12, (int16_t)(right + 1));
        lane8Store(p + 14, (int16_t)(y + height + 1));
    }
}

void w2d_drawLabel(int16_t index, uint8_t *items)
{
    uint8_t *p = items + 86 * index;
    W2D_CALL(w2d_l8_text)(lane8Word(p + 16), lane8Word(p + 2), lane8Word(p + 4), p + 26,
          lane8Word(p + 18), lane8Word(p + 20), lane8Word(p + 22), lane8Word(p + 24), (int8_t)p[6]);
}

void w2d_drawStrv(int16_t index, uint8_t *items, int16_t *depth)
{
    uint8_t *p = items + 86 * index;
    int16_t x = lane8Word(p + 8), y = lane8Word(p + 10);
    int16_t right = lane8Word(p + 12), bottom = lane8Word(p + 14);
    if (*depth) W2D_CALL(w2d_l8_dialog)(x, y, right, bottom);
    else W2D_CALL(w2d_l8_restore)(x, y, right, bottom);
    if (!p[26]) return;
    W2D_CALL(w2d_l8_text)(lane8Word(p + 16), lane8Word(p + 2), lane8Word(p + 4), p + 26,
          lane8Word(p + 18), lane8Word(p + 20), lane8Word(p + 22), lane8Word(p + 24), (int8_t)p[6]);
}

void w2d_resetStrvBounds(uint8_t *items)
{
    int i;
    for (i = 0; i < 50; ++i) {
        uint8_t *p = items + 86 * i;
        lane8Store(p + 8, 4000);
        lane8Store(p + 10, 4000);
        lane8Store(p + 12, -1);
        lane8Store(p + 14, -1);
    }
}

void w2d_xSetStrvColor(int16_t id, int16_t first, int16_t second, int16_t third, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_strvIndex(id, count, items);
    if (i >= 0) {
        uint8_t *p = items + 86 * i;
        if (lane8Word(p + 18) != first || lane8Word(p + 20) != second || lane8Word(p + 22) != third) {
            p[7] = 1;
            lane8Store(p + 18, first);
            lane8Store(p + 20, second);
            lane8Store(p + 22, third);
        }
    }
}
