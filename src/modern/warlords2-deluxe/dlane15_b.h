#ifndef WARLORDS2_DELUXE_DLANE15_B_H
#define WARLORDS2_DELUXE_DLANE15_B_H

#include <stdint.h>

#include "dlane15_b_calls.h"

/* Lane 15 group b: computer diplomacy, quest, site and stack routines of W2.EXE 2.2.4 decompiled in block form
   (research/check-specs-deluxe-lane15b.tsv). state is the game-state segment 3ba8, tiles the map segment 2dc1
   (two bytes per square, 0xe0 per row) and plan the computer plan the far pointer ds:0xb22 points at. Offsets in
   those segments are 16-bit, as in the original. The callees are reached through dlane15_b_calls.c. */

static __inline int16_t l15b_rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static __inline void l15b_wr16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)((uint16_t)value >> 8);
}

/* Offsets in the game-state segment 3ba8. */
enum { L15B_LEVELS = 0xd0, L15B_SIDE = 0x110, L15B_RALLY = 0x116, L15B_DIPLOMACY = 0x11c, L15B_QUESTS_ON = 0x11e,
       L15B_HIDDEN = 0x124, L15B_ALIVE = 0x137, L15B_REMOTE = 0x159, L15B_CAPITAL = 0x193, L15B_CLASSES = 0x710,
       L15B_RUIN_COUNT = 0x80f, L15B_RUINS = 0x811, L15B_RUIN_SIZE = 0x1f, L15B_ITEM_KINDS = 0xcfd,
       L15B_ITEM_SIZE = 0x1d, L15B_QUESTS = 0x1103, L15B_RELATIONS = 0x153b, L15B_CITY_COUNT = 0x157b,
       L15B_CITIES = 0x157d, L15B_CITY_SIZE = 0x41 };

/* The offset of the relation byte of side `from` towards side `to` (3ba8:0x153b + from * 8 + to). */
static __inline uint16_t l15b_rel(int16_t from, int16_t to)
{
    return (uint16_t)(L15B_RELATIONS + (uint16_t)((uint16_t)from << 3) + (uint16_t)to);
}

/* Whether the word of side s in the 8-word table at `table` of the state is set. */
static __inline int l15b_side_word(const uint8_t *state, uint16_t table, int16_t side)
{
    return l15b_rd16(state, (uint16_t)(table + (uint16_t)(side * 2))) != 0;
}

/* dlane15_b_diplomacy.c: 692e:0000. enemy is the word ds:0x7f9e, tally the three 8-word tables at ds:0x7fa0
   (cities bordering each side, cities per owner, cities per owner not hidden from this side) and policy the
   eight words at ds:0x7d32. */
void w2d_aiDiplomacyPhaseBlocks(uint8_t *state, const uint8_t *tiles, const uint8_t *plan, uint8_t *enemy,
                                uint8_t *tally, const uint8_t *policy);

/* dlane15_b_rivals.c: 692e:07b3, 692e:0b0b and 692e:0d6a. threat is the eight words at ds:0x8274. */
void w2d_rallyAgainstHumanBlocks(uint8_t *state, const uint8_t *threat);
int16_t w2d_mayAttackCityBlocks(int16_t city, const uint8_t *state, const uint8_t *plan);
int16_t w2d_avoidHumanConflictBlocks(int16_t opponent, const uint8_t *state, const uint8_t *plan,
                                     const uint8_t *policy);

/* dlane15_b_sites.c: 6a0f:03fd and 6a0f:0915. roster is the byte count at ds:0x8444 followed at +2 by the
   group's far pointers, selected the 22-byte army record the far pointer ds:0x804c points at, panel and
   report the bytes ds:0x2f6e and ds:0x7840. */
void w2d_checkComputerCityQuestBlocks(int16_t x, int16_t y, const uint8_t *state, uint8_t *plan,
                                      const uint8_t *roster);
int16_t w2d_revealNearbySageSiteBlocks(uint8_t *state, const uint8_t *tiles, const uint8_t *selected,
                                       const uint8_t *panel, const uint8_t *report);

/* dlane15_b_stack.c: 6e89:05e0 and 6e89:1191. quit is the byte ds:0xa8, group the eight far pointers at
   ds:0x8028, occupancy the segment 297d (one byte per square, 0x70 per row), steps the nine y steps at ds:0xdbe
   followed by the nine x steps, out the nine words the caller passes. */
int16_t w2d_fightStackAtSquareBlocks(int16_t x, int16_t y, const uint8_t *state, const uint8_t *quit,
                                     const uint8_t *group, const uint8_t *selected);
int16_t w2d_surveyNeighbourSquaresBlocks(int16_t x, int16_t y, uint8_t *out, const uint8_t *state,
                                         const uint8_t *tiles, const uint8_t *occupancy, const uint8_t *steps);

#endif
