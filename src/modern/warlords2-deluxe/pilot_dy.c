#include "pilot_dy.h"

#include <string.h>

#include "assault.h"
#include "computer_neutral.h"
#include "deluxe.h"
#include "map_display.h"
#include "production.h"
#include "saved_city.h"
#include "victory.h"

enum { CITY_RECORD = 65, CITY_LIMIT = 100 };

static uint16_t word16(const uint8_t *block, uint32_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void put_word16(uint8_t *block, uint16_t value)
{
    block[0] = (uint8_t)value;
    block[1] = (uint8_t)(value >> 8);
}

/* 2.2.6 1da8:0f32 (FUN_1da8_0f32): XORs count/4 dwords from a far pointer into *accumulator and returns it. The
   original passes the byte count and the running value by far pointer, so count is the 2 bytes of the word and
   accumulator the 4 of the long; the rebuilt function takes both by value. */
uint32_t w2d_xorChecksumWordsBlocks(const uint8_t *data, const uint8_t *count, uint8_t *accumulator)
{
    uint32_t start = (uint32_t)word16(accumulator, 0) | (uint32_t)word16(accumulator, 2) << 16;
    uint32_t result = w2d_xorChecksumWords(data, 0, word16(count, 0), start);
    put_word16(accumulator, (uint16_t)result);
    put_word16(accumulator + 2, (uint16_t)(result >> 16));
    return result;
}

/* The city functions below read the city table of the game-state segment (4a4b in 2.2.6: 65-byte records from
   offset 0x157d). cities is that table, W2DCityRecord being the same 65 bytes. */

/* 2.2.6 9d53:0000: the original takes the city's index and a unit type. */
int16_t w2d_findCityProductionSlotBlocks(const uint8_t *cities, int16_t city, int16_t type)
{
    return w2d_findCityProductionSlot((const W2DCityRecord *)(cities + CITY_RECORD * city), type);
}

/* 2.2.6 9d53:0779. */
int16_t w2d_cityProductionLevelBlocks(const uint8_t *cities, int16_t city)
{
    return w2d_cityProductionLevel((const W2DCityRecord *)(cities + CITY_RECORD * city));
}

/* 2.2.6 73cc:11cf. */
int w2d_cityProductionUnderwayBlocks(const uint8_t *cities, int16_t city)
{
    return w2d_cityProductionUnderway((const W2DCityRecord *)(cities + CITY_RECORD * city));
}

/* 2.2.6 820d:047a (FUN_820d_047a): the index of the city whose 2 by 2 footprint holds (x, y), or -1. The
   game-state segment holds the city count (4a4b:0x157b) and then the 65-byte records with x at +0 and y at +2;
   cities is the block from the count. */
int16_t w2d_getCityAtBlocks(const uint8_t *cities, int16_t x, int16_t y)
{
    W2DCity list[CITY_LIMIT];
    int16_t count = (int16_t)word16(cities, 0);
    if (count > CITY_LIMIT)
        count = CITY_LIMIT;
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *record = cities + 2 + (uint32_t)CITY_RECORD * (uint32_t)i;
        list[i].position.x = (int16_t)word16(record, 0);
        list[i].position.y = (int16_t)word16(record, 2);
        list[i].owner = 0;
    }
    return w2d_getCityAt(list, count, x, y);
}

/* 2.2.6 820d:0424: fills the 8 side totals (ds:0x8304) from the city count word and records, as above. */
void w2d_countCitiesBySideBlocks(const uint8_t *cities, uint8_t *totals)
{
    int16_t sides[8];
    w2d_countCitiesBySide((const W2DCityRecord *)(cities + 2), (int16_t)word16(cities, 0), sides);
    for (int i = 0; i < 8; ++i)
        put_word16(totals + 2 * i, (uint16_t)sides[i]);
}

/* 2.2.6 73cc:0f76: the original moves the city's x and y in place, through two far pointers. */
void w2d_nearestCityCornerBlocks(int16_t army_x, int16_t army_y, int16_t *city_x, int16_t *city_y)
{
    W2DPoint army = {army_x, army_y}, city = {*city_x, *city_y};
    city = w2d_nearestCityCorner(army, city);
    *city_x = city.x;
    *city_y = city.y;
}

/* 2.2.6 8a12:0851: items is the 29-byte item table (4a4b:0xce9), roads the road map (segment 2820, 112 bytes a
   row); the original returns the standard's position through two far pointers. */
int w2d_standardPlantedAtBlocks(const uint8_t *items, const uint8_t *roads, int side, int16_t *x, int16_t *y)
{
    W2DProduction production;
    W2DPoint at;
    memset(&production, 0, sizeof(production));
    production.items = items;
    production.roads = roads;
    int planted = w2d_standardPlantedAt(&production, side, &at);
    *x = at.x;
    *y = at.y;
    return planted;
}

/* 2.2.6 bb69:1614: the original tests bit 7 of the road map's byte when ds:0x2ffe or ds:0xaf is set and bit 5
   otherwise; flag_a and flag_b are those two bytes. */
uint8_t w2d_hiddenNeighborMaskBlocks(const uint8_t *roads, const uint8_t *flag_a, const uint8_t *flag_b,
                                     int16_t x, int16_t y)
{
    W2DMapViewport view;
    memset(&view, 0, sizeof(view));
    view.roads = roads;
    view.visibility_bit = (*flag_a || *flag_b) ? 0x80 : 0x20;
    return w2d_hiddenNeighborMask(&view, x, y);
}

/* 2.2.6 8643:0000: tiles is the two-byte tile map (segment 2c64), classes the terrain class table (4a4b:0x710). */
int16_t w2d_battleTerrainBlocks(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y)
{
    W2DTerrainTable table = {tiles, (const int8_t *)classes, NULL};
    return w2d_battleTerrain(&table, x, y);
}

/* 2.2.6 9901:1ab2: whether (x, y), moved to the corner of its city, has a harbour square next to it. Same tile
   map and class table as battleTerrain; the original walks the perimeter table at ds:0x2286 through lordsCurmv0. */
int16_t w2d_inPortCityBlocks(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y)
{
    W2DTerrainTable table = {tiles, (const int8_t *)classes, NULL};
    return w2d_inPortCity(&table, x, y);
}
