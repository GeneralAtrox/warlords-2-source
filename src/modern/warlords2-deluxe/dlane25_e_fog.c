#include "dlane25_e.h"

/* Exploring the map (Deluxe 2.2.4 segment bb3d): squares of the road map (segment 297d) whose bit 0x20 is clear
   are still under the fog. */

enum { MAP_WIDTH = 0x70, MAP_HEIGHT = 0x9c, EXPLORED = 0x20, TILE_ROW = 0xe0, HILLS = 10, WIDE_MODE = 2 };
enum { LEFT, RIGHT, TOP, BOTTOM };

/* The square around (x, y) one step out, two on terrain class 10 or in mode 2 (ds:0x7fe6); whether any square of
   it on the map is still under the fog. */
static int hidden_near(int16_t x, int16_t y, const uint8_t *tiles, const uint8_t *classes, const int16_t *mode,
    const uint8_t *roads, int16_t *rect)
{
    int16_t terrain = (int8_t)classes[tiles[(uint16_t)(y * TILE_ROW + x * 2)]];
    int16_t reach = (*mode == WIDE_MODE || terrain == HILLS) ? 2 : 1;
    rect[LEFT] = (int16_t)(x - reach);
    rect[RIGHT] = (int16_t)(x + reach);
    rect[TOP] = (int16_t)(y - reach);
    rect[BOTTOM] = (int16_t)(y + reach);
    for (int16_t sx = rect[LEFT]; sx <= rect[RIGHT]; ++sx) {
        for (int16_t sy = rect[TOP]; sy <= rect[BOTTOM]; ++sy) {
            if (sx < 0 || sx >= MAP_WIDTH || sy < 0 || sy >= MAP_HEIGHT)
                continue;
            if (!(roads[sy * MAP_WIDTH + sx] & EXPLORED))
                return 1;
        }
    }
    return 0;
}

/* 2.2.4 bb3d:19bf: on a hidden map, when fog remains around (x, y), clears ds:0x207e and sends the exposed
   rectangle (1762:1951, which also exposes it here); returns whether it did. */
uint8_t w2d_exposeAroundSquare(int16_t x, int16_t y, const int16_t *hidden, const uint8_t *tiles,
    const uint8_t *classes, const int16_t *mode, const uint8_t *roads, uint8_t *quiet)
{
    int16_t rect[4];
    if (*hidden == 0 || !hidden_near(x, y, tiles, classes, mode, roads, rect))
        return 0;
    *quiet = 0;
    W2D_CALL(w2d_l25_e_exposeMap)(rect[LEFT], rect[TOP], rect[RIGHT], rect[BOTTOM]);
    return 1;
}

/* 2.2.4 bb3d:1aea: the same without sending, exposing the rectangle only here (bb3d:1c15). */
uint8_t w2d_exposeAroundSquareLocal(int16_t x, int16_t y, const int16_t *hidden, const uint8_t *tiles,
    const uint8_t *classes, const int16_t *mode, const uint8_t *roads, uint8_t *quiet)
{
    int16_t rect[4];
    if (*hidden == 0 || !hidden_near(x, y, tiles, classes, mode, roads, rect))
        return 0;
    *quiet = 0;
    W2D_CALL(w2d_l25_e_exposeRect)(rect[LEFT], rect[TOP], rect[RIGHT], rect[BOTTOM]);
    return 1;
}

/* 2.2.4 bb3d:1c15: marks every map square of the rectangle explored (bounds inclusive, clipped to the map). */
void w2d_exposeMapRect(int16_t left, int16_t top, int16_t right, int16_t bottom, uint8_t *roads)
{
    for (int16_t x = left; x <= right; ++x) {
        for (int16_t y = top; y <= bottom; ++y) {
            if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT)
                continue;
            roads[y * MAP_WIDTH + x] |= EXPLORED;
        }
    }
}

/* 2.2.4 bb3d:1e02: twice over the whole map, explores each fogged square whose hidden-neighbour pattern
   (bb3d:1614) draws no fog sprite (ds:0x3235 is 0xff). The two show-all flags (ds:0x2f6e, ds:0xae) are cleared
   meanwhile so that bb3d:1614 tests the explored bit, and restored afterwards. */
void w2d_revealLoneFogSquares(uint8_t *roads, uint8_t *flag_a, uint8_t *flag_b, const uint8_t *sprites)
{
    uint8_t saved_a = *flag_a, saved_b = *flag_b;
    *flag_a = 0;
    *flag_b = 0;
    for (int pass = 0; pass < 2; ++pass) {
        for (int16_t x = 0; x < MAP_WIDTH; ++x) {
            for (int16_t y = 0; y < MAP_HEIGHT; ++y) {
                uint8_t *square = &roads[y * MAP_WIDTH + x];
                if (*square & EXPLORED)
                    continue;
                if (sprites[W2D_CALL(w2d_l25_e_hiddenMask)(x, y)] == 0xff)
                    *square |= EXPLORED;
            }
        }
    }
    *flag_a = saved_a;
    *flag_b = saved_b;
}

/* 2.2.4 bb3d:226c: sets ds:0x3385 and keeps only the low five bits of the word at bytes 6-7 of every square of
   both 9 by 9 map displays (current ds:0x9d26, remembered ds:0x9fc3; the blocks start at the first square's
   byte 6, squares column-major, 8 bytes each). */
void w2d_resetMapSquareOverlays(uint8_t *flag, uint8_t *current, uint8_t *previous)
{
    *flag = 1;
    for (int column = 0; column < 9; ++column) {
        for (int row = 0; row < 9; ++row) {
            int at = column * 0x48 + row * 8;
            previous[at] &= 0x1f;
            previous[at + 1] = 0;
            current[at] &= 0x1f;
            current[at + 1] = 0;
        }
    }
}
