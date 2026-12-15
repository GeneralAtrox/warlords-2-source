#ifndef WARLORDS2_CLASSIC_PILOT_Z6_H
#define WARLORDS2_CLASSIC_PILOT_Z6_H
#include <stdint.h>

#include "random.h"

/* Block forms (original byte layout) of the battle roll, the capitol move and the start-of-game city setup.
   sides is the block at 3c04:0x185 (0x14-byte side records: home x/y at +4/+6, capitol x/y at +0xe/+0x10),
   cities the block at 3c04:0x157b (count word, then 0x41-byte records), active the eight words at 3c04:0x137. */
int16_t w2c_resolveBattleBlock(W2cRandom *r, const uint8_t *rules, const uint8_t *heroSides, uint8_t *casualties,
                               const uint8_t *hero, uint8_t *stacks);
void w2c_repositionCapitolBlock(int16_t side, const uint8_t *active, uint8_t *sides, const uint8_t *cities,
                                uint8_t *counts, const uint8_t *map, const uint8_t *classes);
void w2c_setupCityProductionBlock(W2cRandom *r, uint8_t *cities, uint8_t *row, uint8_t **types, uint8_t **lock);
void w2c_setupCapitalsBlock(W2cRandom *r, const uint8_t *active, const uint8_t *distribute, uint8_t *sides,
                            uint8_t *cities, uint8_t *row, uint8_t *map, uint8_t **types, uint8_t **lock);
#endif
