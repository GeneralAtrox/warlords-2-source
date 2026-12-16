#include "strategic_colors.h"
#include "lane7_calls.h"

enum { PICTURE_MAP = 7, MAP_ROW = 0xe0, SEEN_ROW = 0x70, FOG = 0x1f, WATER = 0x50, AFTER_WATER = 0x60, TABLES = 11 };
#define MAP_PICTURE 0x3125581du

static void point(int16_t x, int16_t y, int which, int16_t colour)
{
    W2C_CALL(w2c_l7Pixel)(MAP_PICTURE, (int16_t)(2 * x + (which & 1)), (int16_t)(2 * y + (which >> 1)), colour);
}

void w2c_updateStrategicMapTilePixels(int16_t load, int16_t x, int16_t y, uint8_t *picture, const uint8_t *map,
    const uint8_t *seen, uint8_t **palette, uint8_t **colors, uint8_t **fog_bottom_right, uint8_t **fog_bottom_left,
    uint8_t **fog_top_right, uint8_t **fog_top_left, uint8_t **bottom_right, uint8_t **bottom_left, uint8_t **top_right,
    uint8_t **top_left)
{
    uint8_t *const *land[4] = {top_left, top_right, bottom_left, bottom_right};
    uint8_t *const *fogged[4] = {fog_top_left, fog_top_right, fog_bottom_left, fog_bottom_right};
    int fog = seen[SEEN_ROW * y + x] & FOG, square = fog ? fog - 1 : map[MAP_ROW * y + 2 * x];
    if (load) W2C_CALL(w2c_l7LoadColors)();
    *palette = *colors;
    W2C_CALL(w2c_l4LoadPicture)(PICTURE_MAP);
    for (int i = 0; i < l4_planes(picture); ++i)
        l4_putLong(picture, L4_PLANE_AT + 4 * i, W2C_CALL(w2c_l4LockPlane)(l4_long(picture, L4_PLANE_HANDLES + 4 * i)));
    if (square >= WATER && square < AFTER_WATER) {
        for (int i = 0; i < 4; ++i) point(x, y, i, W2C_CALL(w2c_l4Dice)(1, 3, 1));
        return;
    }
    for (int i = 0; i < 4; ++i) {
        const uint8_t *table = fog ? *fogged[i] : *land[i];
        point(x, y, i, l4_word(*palette, 2 * (int8_t)table[square]));
    }
    if (load) W2C_CALL(w2c_l7FreeColors)();
}

void w2c_freeStrategicMapColors(const uint8_t *tables)
{
    for (int i = TABLES; i-- > 0;) W2C_CALL(w2c_l4Free)(l4_long(tables, 4 * i));
}
