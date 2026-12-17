#include "dlane8_ui.h"

/* The damaged region includes the old and new horizontal spans.
   Its top always follows the current baseline. */
static void measureStrv(uint8_t *p)
{
    int x = lane8Word(p + 2), y = lane8Word(p + 4);
    int16_t font = lane8Word(p + 16);
    int16_t height = W2D_CALL(w2d_l8_height)(p + 26, font);
    int16_t bottom = (int16_t)(y + height + 2);
    int width = W2D_CALL(w2d_l8_width)(p + 26, font);
    int16_t left, right;
    if (p[6] == 1) {
        left = (int16_t)(x - width / 2 - 1);
        right = (int16_t)(x + width / 2 + 1);
    } else if (p[6] == 2) {
        left = (int16_t)(x - width - 1);
        right = (int16_t)(x + 1);
    } else {
        left = (int16_t)(x - 1);
        right = (int16_t)(x + width);
    }
    if (left < lane8Word(p + 8)) lane8Store(p + 8, left);
    if (right > lane8Word(p + 12)) lane8Store(p + 12, right);
    lane8Store(p + 10, (int16_t)(y - 1));
    if (bottom > lane8Word(p + 14)) lane8Store(p + 14, bottom);
}

void w2d_xSetStrv(int16_t id, uint8_t *text, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_strvIndex(id, count, items);
    uint8_t *p;
    if (i < 0) return;
    p = items + i * 86;
    if (!strcmp((char *)p + 26, (char *)text)) return;
    strcpy((char *)p + 26, (char *)text);
    p[7] = 1;
    *dirty = 1;
    measureStrv(p);
}

void w2d_xSetStrvf(int16_t id, uint8_t *format, uint8_t *args, uint8_t *text, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_strvIndex(id, count, items);
    uint8_t *p;
    if (i < 0) return;
    p = items + i * 86;
    W2D_CALL(w2d_l8_format)(text, format, args);
    if (!strcmp((char *)p + 26, (char *)text)) return;
    strcpy((char *)p + 26, (char *)text);
    p[7] = 1;
    *dirty = 1;
    measureStrv(p);
}

void w2d_clearStrv(int16_t id, uint8_t *empty)
{
    W2D_CALL(w2d_l8_setStrv)(id, empty);
}

void w2d_putStrv(uint8_t *record, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_strvIndex(lane8Word(record), count, items);
    uint8_t *p;
    if (i < 0 && *count >= 50) return;
    record[7] = 1;
    if (i < 0) i = (*count)++;
    p = items + i * 86;
    memcpy(p, record, 86);
    *dirty = 1;
    measureStrv(p);
}
