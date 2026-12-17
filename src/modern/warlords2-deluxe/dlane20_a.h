#ifndef WARLORDS2_DELUXE_DLANE20_A_H
#define WARLORDS2_DELUXE_DLANE20_A_H

#include <stdint.h>

#include "dlane20_a_calls.h"

/* Lane 20 group a (research/check-specs-deluxe-lane20a.tsv): Deluxe 2.2.4 segment 9d28, the army-type table
   lookups and the buy dialog's unit popup, and segment a3fc, razing an own city from the city dialog. Each routine
   takes the original's globals as blocks in the original byte layout; the original callees are bound through
   dlane20_a_calls.c. units is the unit table the far pointer ds:0x2406 holds, game the game-state segment 3ba8,
   quiet the no-drawing word ds:0x37e2, city the city dialog's city ds:0xf16, name the text buffer ds:0x8dca and
   text the original's stack buffer it formats into (b200:fdae). */

/* dlane20_a_units.c */
void w2d_popupListedArmyType(int16_t position, int16_t x, int16_t y, const uint8_t *units);
int16_t w2d_lookupArmyTypeCost(int16_t type, int16_t *turns, int16_t *strength, int16_t *upkeep, int16_t *cost,
                               int16_t *moves, const uint8_t *units);
void w2d_lookupArmyTypeStats(int16_t type, int16_t *turns, int16_t *strength, int16_t *upkeep, int16_t *moves,
                             const uint8_t *units);
void w2d_copyArmyTypeRecord(int16_t type, uint8_t *record, const uint8_t *units);
uint32_t w2d_armyTypeName(int16_t type, uint8_t *name, const uint8_t *units);

/* dlane20_a_raze.c */
void w2d_confirmRazeCity(const int16_t *city, const uint8_t *game, uint8_t *text);
void w2d_msgRazeOwnCity(int16_t side, int16_t city, int16_t amount, uint8_t *game, const int16_t *quiet);
void w2d_razeCityAndRedrawMap(int16_t x, int16_t y, const int16_t *quiet);

enum {
    L20A_UNIT_SIZE = 62, L20A_UNIT_COUNT = 29, L20A_UNIT_NAME = 2, L20A_UNIT_STRENGTH = 0x16,
    L20A_UNIT_TURNS = 0x18, L20A_UNIT_UPKEEP = 0x1a, L20A_UNIT_MOVES = 0x1c, L20A_UNIT_COST = 0x1e
};

static inline int16_t l20a_rd16(const uint8_t *block, int32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static inline void l20a_wr16(uint8_t *block, int32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

#endif
