#ifndef WARLORDS2_DELUXE_PILOT_DA_H
#define WARLORDS2_DELUXE_PILOT_DA_H
#include <stdint.h>

/* Block-form versions of Deluxe 2.2.6 functions for tools/check_function.py, in the style of pilot_dy.h: each takes
   the original's arguments and globals as pointers to blocks with the original byte layout and calls the rebuilt
   function, which stays the behaviour reference. This file: palette cycles, army and map tile rows. */

void w2d_xStopColorCycleBlocks(uint8_t *cycles, int16_t first);
void w2d_stopMapColorCyclesBlocks(uint8_t *cycles, uint8_t *map_first);
void w2d_invalidateMapDisplayBlocks(uint8_t *flag);
void w2d_setOfferedHeroNameBlocks(uint8_t *hero_name, const uint8_t *name);
int16_t w2d_canUseLastArmyMoveBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *roads,
                                     const uint8_t *selected, int16_t points);
int16_t w2d_clearVacatedArmyTileBlocks(uint8_t *tiles, const uint8_t *state, int16_t x, int16_t y);
void w2d_rebuildOccupancyBlocks(uint8_t *tiles, const uint8_t *state);
uint8_t w2d_canVectorArmyLandBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *attributes,
                                    const uint8_t *costs, int16_t type, int16_t x, int16_t y);
int16_t w2d_heroItemStrengthBlocks(const uint8_t *state, int16_t offset, int16_t segment, uint8_t *count,
                                   uint8_t *list, uint8_t *names, uint16_t army_segment);
/* Shared with pilot_dc2.c: the item query's scratch writes and the army a far pointer names (-1 for none). */
void w2d_itemQueryScratch(const uint8_t *state, int16_t army, uint8_t *count, uint8_t *list, uint8_t *names);
int16_t w2d_armyIndexFromFar(const uint8_t *state, uint16_t offset, uint16_t segment, uint16_t army_segment);
void w2d_collectComputerHeroesBlocks(uint8_t *out, uint8_t *plan, const uint8_t *state, const uint8_t *tiles,
                                     uint8_t *count, uint8_t *list, uint8_t *names);
#endif
