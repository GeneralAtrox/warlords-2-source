#include "dlane6_ui.h"
/* An area is eight words. Word five contains two independent byte flags. */
static void markArea(int16_t *area, uint8_t value)
{
    ((uint8_t *)area)[10] = value;
}

int16_t w2d_areaIndex(int16_t id, int16_t *count, int16_t *areas)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (areas[8 * i] == id) return i;
    return -1;
}

void w2d_markArea(int16_t id, int16_t *count, int16_t *areas, uint8_t *dirty)
{
    int16_t i = w2d_areaIndex(id, count, areas);
    if (i >= 0) {
        markArea(&areas[8 * i], 1);
        *dirty = 1;
    }
}

void w2d_markAllAreas(int16_t *count, int16_t *areas, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i)
        markArea(&areas[8 * i], 1);
    *dirty = 1;
}

void w2d_markAreasInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, int16_t *areas, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &areas[8 * i];
        if ((int16_t)(x - p[3]) <= p[1] && (int16_t)(y - p[4]) <= p[2] &&
            p[1] <= right && p[2] <= bottom)
            markArea(p, 1);
    }
    *dirty = 1;
}

int16_t w2d_refreshAreas(int16_t *count, int16_t *areas)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &areas[8 * i];
        if ((uint8_t)p[5]) {
            W2D_CALL(w2d_l6_drawArea)(i);
            markArea(p, 0);
        }
    }
    return 0;
}

void w2d_putArea(int16_t id, int16_t x, int16_t y, int16_t width, int16_t height, int16_t flags, int16_t image, int16_t state, int16_t *count, int16_t *areas, uint8_t *dirty)
{
    int16_t i = w2d_areaIndex(id, count, areas);
    int16_t record[8] = {id, x, y, width, height, flags, image, state};
    if (i < 0) {
        if (*count >= 32) return;
        i = (*count)++;
    }
    markArea(record, 1);
    memcpy(&areas[8 * i], record, sizeof record);
    *dirty = 1;
}

void w2d_removeArea(int16_t id, int16_t *count, int16_t *areas)
{
    int16_t i = w2d_areaIndex(id, count, areas);
    if (i < 0) return;
    for (; i < *count - 1; ++i)
        memcpy(&areas[8 * i], &areas[8 * (i + 1)], 16);
    --*count;
}

void w2d_enableArea(int16_t id, int16_t *count, int16_t *areas)
{
    int16_t i = w2d_areaIndex(id, count, areas);
    if (i >= 0) areas[8 * i + 7] = 0;
}

void w2d_disableArea(int16_t id, int16_t *count, int16_t *areas)
{
    int16_t i = w2d_areaIndex(id, count, areas);
    if (i >= 0) areas[8 * i + 7] = -1;
}

int16_t w2d_getAreaAt(int16_t x, int16_t y, int16_t *count, int16_t *areas)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &areas[8 * i];
        if (!p[7] && p[1] <= x && x < (int16_t)(p[1] + p[3]) &&
            p[2] <= y && y < (int16_t)(p[2] + p[4]))
            return p[0];
    }
    return 0;
}

void w2d_moveArea(int16_t id, int16_t x, int16_t y, int16_t redraw, int16_t *count, int16_t *areas, uint8_t *dirty, int16_t *depth)
{
    int16_t i = w2d_areaIndex(id, count, areas);
    if (i >= 0) {
        int16_t *p = &areas[8 * i];
        if (redraw) {
            int16_t right = (int16_t)(p[1] + p[3]), bottom = (int16_t)(p[2] + p[4]);
            if (*depth > 0) W2D_CALL(w2d_l6_dialog)(p[1], p[2], right, bottom);
            else W2D_CALL(w2d_l6_screen)(p[1], p[2], right, bottom);
        }
        p[1] = x;
        p[2] = y;
        markArea(p, 1);
        *dirty = 1;
        if (redraw) W2D_CALL(w2d_l6_drawArea)(i);
    }
}

int16_t w2d_drawArea(int16_t index, int16_t *areas, int16_t *depth, uint32_t *callback, int16_t *image)
{
    int16_t *p = &areas[8 * index];
    if ((uint16_t)p[5] >> 8) {
        if (*callback) W2D_CALL(w2d_l6_custom)(p[0]);
    } else if (p[6]) {
        if (!W2D_CALL(w2d_l6_resource)(8, p[6], image)) return 23;
        if ((uint8_t)image[6]) {
            int16_t right = (int16_t)(p[1] + p[3] - 1), bottom = (int16_t)(p[2] + p[4] - 1);
            if (*depth) W2D_CALL(w2d_l6_dialog)(p[1], p[2], right, bottom);
            else W2D_CALL(w2d_l6_screen)(p[1], p[2], right, bottom);
            W2D_CALL(w2d_l6_transparent)(image[1], image[2], image[3], image[4], image[5], p[1], p[2]);
        } else {
            W2D_CALL(w2d_l6_blit)(image[1], image[2], image[3], image[4], image[5], p[1], p[2]);
        }
    }
    return 0;
}

