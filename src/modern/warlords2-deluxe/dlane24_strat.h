#ifndef WARLORDS2_DELUXE_DLANE24_STRAT_H
#define WARLORDS2_DELUXE_DLANE24_STRAT_H

#include "dlane24.h"

/* The strategic map of Deluxe 2.2.4 (segment b21f): two pixels a map square, 224 by 312, kept as three pictures
   that overlap: rows 0-99, rows 0x56-0xd5 and rows 0xba on. Each comes in three sets: the land (0x9b), the map as
   it is shown (0x9e) and the mask of squares the viewer has not seen (0xa1).
   map is 2dc1:0000 (a word a square, 112 squares a row), seen 297d:0000 (a byte a square). */

enum { L24_LAND = 0x9b, L24_SHOWN = 0x9e, L24_UNSEEN = 0xa1, L24_STRIPS = 3 };
enum { L24_STRIP_W = 0xe0, L24_STRIP_0 = 0, L24_STRIP_1 = 0x56, L24_STRIP_2 = 0xba, L24_END_0 = 0x64, L24_END_1 = 0xc8 };
enum { L24_MAP_W = 0x70, L24_MAP_H = 0x9c, L24_MAP_ROW = 2 * L24_MAP_W };
enum { L24_TERRAIN = 0x710, L24_TERRAIN_CITY = 0xa, L24_HIDDEN_MAP = 0x124, L24_COMPUTER = 0xd0, L24_WATCH = 0x159 };
enum { L24_CITY_COUNT = 0x157b, L24_CITY = 0x157d, L24_CITY_SIZE = 0x41, L24_CITY_Y = 2, L24_CITY_OWNER = 0x15,
    L24_CITY_BUILDS = 0x2d, L24_CITY_VECTOR = 0x31, L24_CITY_TO_X = 0x33, L24_CITY_TO_Y = 0x35, L24_NOWHERE = -2 };
enum { L24_WHITE = 0xff, L24_MAP_PICTURES = 0x6f };
enum { L24_DIALOG_X = 0x14, L24_DIALOG_Y = 0x14, L24_MAIN_X = 0x190, L24_MAIN_Y = 0x1e };

static __inline int16_t l24_city(const uint8_t *game, int16_t city, int16_t field)
{
    return l24_rd16(game, (uint16_t)(L24_CITY + city * L24_CITY_SIZE + field));
}

static __inline int16_t l24_cityByte(const uint8_t *game, int16_t city, int16_t field)
{
    return (int8_t)game[(uint16_t)(L24_CITY + city * L24_CITY_SIZE + field)];
}

static __inline uint32_t l24_square(int16_t x, int16_t y)
{
    return (uint32_t)(y * L24_MAP_ROW + x * 2);
}

static __inline int16_t l24_terrain(const uint8_t *game, const uint8_t *map, int16_t x, int16_t y)
{
    return (int8_t)game[L24_TERRAIN + map[l24_square(x, y)]];
}

/* Whether the viewer is a side the computer plays and nobody watches it. */
static __inline int l24_unwatched(const uint8_t *game, int16_t viewer)
{
    return l24_rd16(game, L24_COMPUTER + 2 * viewer) != 0 && l24_rd16(game, L24_WATCH) == 0;
}

/* Row of the map where strip k starts. */
int16_t l24_stripTop(int16_t strip);
/* Whether an item at row y is drawn in strip k (an item can be in two). */
int l24_inStrip(int16_t strip, int16_t y);
/* Copies a part of the small map pictures to (x, y); cell is its x, y, width and height. solid copies colour 0. */
void l24_stratIcon(int solid, const uint8_t *cell, int16_t x, int16_t y);
void l24_stratShield(int16_t side, int16_t pattern, int16_t x, int16_t y);
void l24_stratLine(int16_t strip, int16_t x, int16_t y, int16_t x2, int16_t y2);
/* A white box, in the strips of row y. */
void l24_stratBox(int16_t y, int16_t left, int16_t top, int16_t right, int16_t bottom);
/* Puts the three strips on the screen, (x, y) the map's corner. */
void l24_stratToScreen(int16_t x, int16_t y);
void l24_stratToMain(const uint8_t *box);

#endif
