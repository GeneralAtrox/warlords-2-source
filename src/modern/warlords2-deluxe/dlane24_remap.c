#include <stdio.h>
#include <string.h>

#include "dlane24_remap.h"

/* Paints the strategic map's land pictures from the map's terrain (Deluxe 2.2.4, segment b538). */

enum { NONE = 4, RANDOMS = 255, MAPPED = 9, NAME = 80 };

static const uint8_t *tile_ink(const uint8_t *colors, const uint8_t *map, int16_t x, int16_t y)
{
    return l24_ink(colors, l24_rd16(colors, L24_TILE_KIND + 2 * map[l24_square(x, y)]));
}

static int16_t cover(const uint8_t *colors, const uint8_t *map, int16_t x, int16_t y, int16_t table, int16_t pixel)
{
    const int16_t shape = l24_rd16(colors, L24_TILE_SHAPE + 2 * map[l24_square(x, y)]);
    return l24_rd16(colors, (uint32_t)(table + shape * 8 + pixel * 2));
}

/* The colour of one pixel for the kinds of terrain that do not depend on chance or height: -1 when it is another. */
static int plain_pixel(const uint8_t *colors, const uint8_t *map, int16_t x, int16_t y, int16_t pixel, int16_t *color)
{
    static const uint8_t step[L24_PIXELS] = { 0, 1, 8, 9 };
    const uint8_t *const ink = tile_ink(colors, map, x, y);
    const uint8_t kind = ink[L24_INK_KIND];
    const int16_t at = (int16_t)((y * 2 % 8 * 8 + x * 2 % 8 + step[pixel]) % 64);
    const int16_t patterned = (int8_t)ink[L24_INK_PATTERN + at];
    const int16_t four = cover(colors, map, x, y, L24_COVER_FOUR, pixel);
    int16_t pick = 0;
    switch (kind) {
    case L24_INK_SOLID: break;
    case L24_INK_PATTERNED: pick = cover(colors, map, x, y, L24_COVER_LAND, pixel) ? patterned : 0; break;
    case L24_INK_FOUR: pick = four; break;
    case L24_INK_THREE: pick = cover(colors, map, x, y, L24_COVER_THREE, pixel); break;
    case L24_INK_TWO: pick = cover(colors, map, x, y, L24_COVER_LAND, pixel); break;
    case L24_INK_PATTERN_EDGED: pick = four == 2 ? 4 : four == 3 ? 5 : four ? patterned : 0; break;
    default: return 0;
    }
    *color = l24_rd16(ink, 2 * pick);
    return 1;
}

/* The edges of a spotted terrain with a border: the place of its colour, or -1. */
static int16_t spot_edge(const uint8_t *colors, const uint8_t *map, int16_t x, int16_t y, int16_t pixel)
{
    const int16_t four = cover(colors, map, x, y, L24_COVER_FOUR, pixel);
    if (tile_ink(colors, map, x, y)[L24_INK_KIND] != L24_INK_SPOTS_EDGED)
        return -1;
    return (int16_t)(four == 2 ? 5 : four == 3 ? 6 : -1);
}

static void lay_road(const uint8_t *colors, uint8_t road, int16_t *pixels)
{
    const int16_t shape = l24_rd16(colors, L24_ROAD_SHAPE + 2 * ((road & L24_ROAD) - 1));
    for (int16_t i = 0; i < L24_PIXELS; ++i) {
        if (l24_rd16(colors, (uint32_t)(L24_COVER_ROAD + shape * 8 + i * 2)))
            pixels[i] = l24_rd16(colors, L24_INKS);
    }
}

static void set_pixel(int16_t x, int16_t y, int16_t pixel, int16_t color, const uint8_t *across, const uint8_t *down)
{
    const int16_t strip = (int16_t)(y < 0x32 ? 0 : y < 0x64 ? 1 : 2);
    const int16_t row = (int16_t)(y - (strip == 0 ? 0 : strip == 1 ? 0x2b : 0x5d));
    W2D_CALL(w2d_l24_setColor)(color);
    W2D_CALL(w2d_l24_setPixel)((int16_t)(L24_LAND + strip), (int16_t)(x * 2 + l24_rd16(across, 2 * pixel)),
        (int16_t)(row * 2 + l24_rd16(down, 2 * pixel)));
}

static void name_land(const char *format, int16_t picture, const uint8_t *directory, const uint8_t *colors, uint8_t *name)
{
    snprintf((char *)name, NAME, format, (const char *)directory, (const char *)(colors + L24_BASE_PICTURE));
    W2D_CALL(w2d_l24_nameLand)(picture, name);
}

/* 2.2.4 b538:068b: paints the whole map, on the terrain set's own pictures when it has them; then pixels of colour 0
   leave the picture as it is. pixels keeps the last square's colours, for a kind of terrain that does not exist.
   across and down are ds:0x2e66 and 0x2e6e, the places of a square's four pixels. */
void w2d_buildStrategicMap(const int16_t *handle, uint32_t *address, const uint8_t *directory, const uint8_t *colors,
    const uint8_t *map, const uint8_t *seen, const uint8_t *across, const uint8_t *down, int16_t *pixels,
    uint8_t *name)
{
    int8_t random[RANDOMS];
    int slopes = 0;
    *address = W2D_CALL(w2d_l24_lockColors)(*handle);
    const int own = _strnicmp((const char *)(colors + L24_BASE_PICTURE), "None", NONE) != 0;
    if (own) {
        name_land("%s\\%s0", L24_LAND, directory, colors, name);
        name_land("%s\\%s1", L24_LAND + 1, directory, colors, name);
        name_land("%s\\%s2", L24_LAND + 2, directory, colors, name);
    } else {
        memcpy(name, "None", NONE + 1);
        for (int16_t k = 0; k < L24_STRIPS; ++k)
            W2D_CALL(w2d_l24_nameLand)((int16_t)(L24_LAND + k), name);
    }
    for (int16_t k = 0; k < L24_STRIPS; ++k)
        W2D_CALL(w2d_l24_loadPicture)((int16_t)(L24_LAND + k));
    for (int16_t k = 0; !own && k < L24_STRIPS; ++k)
        W2D_CALL(w2d_l24_clearPicture)((int16_t)(L24_LAND + k));
    W2D_CALL(w2d_l24_unlockBlock)(*handle);
    for (int16_t i = 0; i < RANDOMS; ++i)
        random[i] = (int8_t)W2D_CALL(w2d_l24_diceFew)(1, 4, 0);
    *address = W2D_CALL(w2d_l24_lockColors)(*handle);
    for (int16_t i = 0; i < L24_TERRAINS; ++i)
        slopes |= l24_ink(colors, i)[L24_INK_KIND] == L24_INK_SLOPES;
    if (slopes)
        W2D_CALL(w2d_l24_setupHeights)();
    W2D_CALL(w2d_l24_unlockBlock)(*handle);
    int16_t next = 0;
    for (int16_t y = 0; y < L24_MAP_H; ++y) {
        for (int16_t x = 0; x < L24_MAP_W; ++x) {
            const uint8_t road = seen[y * L24_MAP_W + x];
            *address = W2D_CALL(w2d_l24_lockColors)(*handle);
            const uint8_t *const ink = tile_ink(colors, map, x, y);
            for (int16_t i = 0; i < L24_PIXELS && ink[L24_INK_KIND] < MAPPED; ++i) {
                int16_t pick = spot_edge(colors, map, x, y, i);
                if (plain_pixel(colors, map, x, y, i, &pixels[i]))
                    continue;
                if (ink[L24_INK_KIND] == L24_INK_SLOPES) {
                    pick = W2D_CALL(w2d_l24_slopeColor)(x, y, i);
                } else if (pick < 0) {
                    pick = 0;
                    if (cover(colors, map, x, y, L24_COVER_LAND, i)) {
                        pick = random[next];
                        next = (int16_t)((next + 1) % RANDOMS);
                    }
                }
                pixels[i] = l24_rd16(ink, 2 * pick);
            }
            if (road & L24_ROAD)
                lay_road(colors, road, pixels);
            W2D_CALL(w2d_l24_unlockBlock)(*handle);
            for (int16_t i = 0; i < L24_PIXELS; ++i) {
                if (pixels[i] || !own)
                    set_pixel(x, y, i, pixels[i], across, down);
            }
        }
    }
}

/* 2.2.4 b538:11ee: paints one square again, without chance: spots take their colours in order and slopes the flat one.
   across and down are ds:0x2e76 and 0x2e7e. */
void w2d_updateStrategicMapSquare(int16_t x, int16_t y, const int16_t *handle, uint32_t *address, const uint8_t *colors,
    const uint8_t *map, const uint8_t *seen, const uint8_t *across, const uint8_t *down, int16_t *pixels)
{
    const uint8_t road = seen[y * L24_MAP_W + x];
    *address = W2D_CALL(w2d_l24_lockColors)(*handle);
    const uint8_t *const ink = tile_ink(colors, map, x, y);
    for (int16_t i = 0; i < L24_PIXELS && ink[L24_INK_KIND] < MAPPED; ++i) {
        int16_t pick = spot_edge(colors, map, x, y, i);
        if (plain_pixel(colors, map, x, y, i, &pixels[i]))
            continue;
        if (ink[L24_INK_KIND] == L24_INK_SLOPES)
            pick = 3;
        else if (ink[L24_INK_KIND] == L24_INK_SPOTS)
            pick = (int16_t)(i + 1);
        else if (pick < 0)
            pick = (int16_t)(cover(colors, map, x, y, L24_COVER_LAND, i) ? i + 1 : 0);
        pixels[i] = l24_rd16(ink, 2 * pick);
    }
    if (road & L24_ROAD)
        lay_road(colors, road, pixels);
    W2D_CALL(w2d_l24_unlockBlock)(*handle);
    for (int16_t i = 0; i < L24_PIXELS; ++i)
        set_pixel(x, y, i, pixels[i], across, down);
}
