#ifndef WARLORDS2_DELUXE_DLANE15_D_H
#define WARLORDS2_DELUXE_DLANE15_D_H

#include <stdint.h>

#include "dlane15_d_calls.h"

/* Lane 15 group D: the computer's neutral-city and search-army code of W2.EXE 2.2.4 segment 6fc5, decompiled
   in block form (research/check-specs-deluxe-lane15d.tsv). state is the game-state segment 3ba8, map the segment
   2dc1 (tiles from 0, the 22-byte army records from 0x8880), roads the 112 x 156 byte map of segment 297d, plan
   the computer side's record behind the far pointer ds:0xb22. Callees go through dlane15_d_calls.h. */

static __inline int16_t l15d_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l15d_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* Game state 3ba8. */
enum { L15D_SIDE = 0x110, L15D_HIDDEN = 0x124, L15D_ARMY_COUNT = 0x181, L15D_CLASSES = 0x710,
       L15D_CITY_COUNT = 0x157b, L15D_CITIES = 0x157d, L15D_CITY_SIZE = 65, L15D_OWNER = 21 };
/* Segment 2dc1 and its army records. */
enum { L15D_ARMY_SEG = 0x2dc1, L15D_ARMIES = 0x8880, L15D_ARMY_SIZE = 22, L15D_ROW = 224, L15D_WIDTH = 112,
       L15D_HEIGHT = 156 };
enum { L15D_X = 0, L15D_Y = 2, L15D_TYPE = 4, L15D_ARMY_OWNER = 5, L15D_SPEED = 6, L15D_MOVES = 7, L15D_STRENGTH = 8,
       L15D_HOME = 9, L15D_FLAGS = 0xc, L15D_TASK = 0xe, L15D_TARGET = 0xf, L15D_GROUP = 0x11, L15D_ORDER_X = 0x12,
       L15D_ORDER_Y = 0x14, L15D_HERO = 28 };
/* The computer plan record. */
enum { L15D_CITIES_HELD = 2, L15D_TARGETS = 6, L15D_EXCLUDED = 0x46, L15D_DEFENSIVE = 0x48, L15D_POSTURE = 0x56,
       L15D_CITY_FLAGS = 0x11e, L15D_ASSAULTS = 0x24c, L15D_ASSAULT_SIZE = 0x5c, L15D_EXTRA = 0x40c };

static __inline uint8_t *l15d_army(uint8_t *map, int16_t army)
{
    return map + (uint16_t)(L15D_ARMIES + L15D_ARMY_SIZE * army);
}

static __inline int16_t l15d_cityX(const uint8_t *state, int16_t city)
{
    return l15d_rd16(state, (uint32_t)(L15D_CITIES + L15D_CITY_SIZE * city));
}

static __inline int16_t l15d_cityY(const uint8_t *state, int16_t city)
{
    return l15d_rd16(state, (uint32_t)(L15D_CITIES + L15D_CITY_SIZE * city + 2));
}

static __inline uint8_t l15d_cityOwner(const uint8_t *state, int16_t city)
{
    return state[L15D_CITIES + L15D_CITY_SIZE * city + L15D_OWNER];
}

static __inline uint16_t l15d_tile(int16_t x, int16_t y)
{
    return (uint16_t)(y * L15D_ROW + x * 2);
}

static __inline uint8_t l15d_class(const uint8_t *state, const uint8_t *map, int16_t x, int16_t y)
{
    return state[L15D_CLASSES + map[l15d_tile(x, y)]];
}

static __inline uint8_t l15d_road(const uint8_t *roads, int16_t x, int16_t y)
{
    return roads[(uint16_t)(y * L15D_WIDTH + x)];
}

/* The order list the original builds on its stack: the army, then seven -1 words. */
static __inline void l15d_list(uint8_t *work, int16_t army)
{
    for (int i = 8; i-- > 0;)
        l15d_wr16(work, (uint32_t)(2 * i), -1);
    l15d_wr16(work, 0, army);
}

/* dlane15_d_neutral.c */
void w2d_closeBlockedNeutralPosturesBlocks(const uint8_t *state, uint8_t *plan, uint8_t *work);
void w2d_sendCitySearchArmiesBlocks(int16_t city, int16_t flyers, const uint8_t *state, uint8_t *map,
                                    const uint8_t *plan, const uint8_t *types, const uint8_t *abort);
void w2d_moveThisSearchArmyBlocks(int16_t army, int16_t city, uint8_t *map, const uint8_t *abort, uint8_t *work);
void w2d_moveThisSearchArmy2Blocks(int16_t army, int16_t city, const uint8_t *state, uint8_t *map,
                                   const uint8_t *types, const uint8_t *abort, uint8_t *work);

/* dlane15_d_orders.c */
void w2d_moveSearchArmyToBlocks(int16_t army, int16_t x, int16_t y, uint8_t *map, const uint8_t *selected,
                                const uint8_t *abort);
int16_t w2d_scanSearchCityBlocks(int16_t army, uint8_t *x, uint8_t *y, const uint8_t *state, uint8_t *map,
                                 const uint8_t *plan);
int16_t w2d_neutralOkBlocks(int16_t army, int16_t x, int16_t y, const uint8_t *state, uint8_t *map,
                            const uint8_t *plan, const uint8_t *selected, const uint8_t *abort, uint8_t *work);
int16_t w2d_specialOkBlocks(int16_t army, int16_t x, int16_t y, const uint8_t *state, uint8_t *map,
                            const uint8_t *types, uint8_t *selected, const uint8_t *abort, uint8_t *work);

/* dlane15_d_scan.c */
int16_t w2d_scanSearchMapBlocks(int16_t army, uint8_t *x, uint8_t *y, uint8_t *kind, uint8_t *nx, uint8_t *ny,
                                const uint8_t *state, uint8_t *map, const uint8_t *roads, const uint8_t *costs,
                                const uint8_t *bonus, const uint8_t *status);
void w2d_scanTestCityBlocks(int16_t army, int16_t x, int16_t y, uint8_t *kind, uint8_t *nx, uint8_t *ny,
                            uint8_t *map, const uint8_t *roads, const uint8_t *status);
void w2d_scanTestSiteBlocks(int16_t army, int16_t x, int16_t y, uint8_t *kind, uint8_t *nx, uint8_t *ny,
                            uint8_t *map, const uint8_t *roads);

#endif
