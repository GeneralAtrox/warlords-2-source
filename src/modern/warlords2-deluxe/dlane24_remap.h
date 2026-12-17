#ifndef WARLORDS2_DELUXE_DLANE24_REMAP_H
#define WARLORDS2_DELUXE_DLANE24_REMAP_H

#include "dlane24_strat.h"

/* How the strategic map is painted from the map's terrain in Deluxe 2.2.4 (segment b538): an EMS block (handle
   ds:0x9bfc, address ds:0x9bf8) with mapcol.dat, the terrain set's terrinfo.dat and a height for every square.
   mapcol.dat: for each of 192 map tiles its terrain kind and its shape, then for 17 shapes which of the square's
   four pixels they cover, in four tables; the second is for the roads of the 17 road tiles.
   terrinfo.dat: a line count, ten names, ten texts, the picture to paint on, ten colour records and four numbers. */

enum { L24_TILE_KIND = 0, L24_TILE_SHAPE = 0x180, L24_COVER_LAND = 0x300, L24_ROAD_SHAPE = 0x388, L24_COVER_ROAD = 0x3aa,
    L24_COVER_THREE = 0x432, L24_COVER_FOUR = 0x4ba, L24_TERRINFO = 0x542, L24_BASE_PICTURE = 0x7ff, L24_INKS = 0x80f,
    L24_INK_SIZE = 0x54, L24_TERRAINS = 10, L24_NUMBERS = 0xb57, L24_HEIGHTS = 0xb5b };
/* A colour record. */
enum { L24_INK_HEIGHT = 0xe, L24_INK_PEAKS = 0x10, L24_INK_KIND = 0x12, L24_INK_PATTERN = 0x13 };
enum { L24_INK_SOLID = 0, L24_INK_PATTERNED = 1, L24_INK_SLOPES = 2, L24_INK_FOUR = 3, L24_INK_THREE = 4, L24_INK_TWO = 5,
    L24_INK_SPOTS = 6, L24_INK_SPOTS_EDGED = 7, L24_INK_PATTERN_EDGED = 8 };
enum { L24_PIXELS = 4, L24_ROAD = 0x1f };

static __inline uint32_t l24_heightAt(int16_t x, int16_t y)
{
    return (uint16_t)(L24_HEIGHTS + x * L24_MAP_H + y);
}

static __inline const uint8_t *l24_ink(const uint8_t *colors, int16_t terrain)
{
    return colors + L24_INKS + terrain * L24_INK_SIZE;
}

#endif
