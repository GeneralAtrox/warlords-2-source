#ifndef WARLORDS2_CLASSIC_LANE9C_HERO_ASSAULT_H
#define WARLORDS2_CLASSIC_LANE9C_HERO_ASSAULT_H
#include <stdint.h>

/* dos_check entry for 1.02 6087:0b75, in block form (compare library only). */

/* 1.02 6087:0b75 (auto_str_hero_assault): hero heroes[slot] (words at targets +0, 2 * slot) in city
   targets[+0xc + 2 * slot] (-1 for none) assaults the enemy city at targets +0x38. state is the block at ds:0x5dfe,
   modes ds:0x5dfa, multiple ds:0x2bda, preview ds:0x2ea6, turn the round word 3c04:0x135, flag124 the word 3c04:0x124
   and ai the player record the far pointer at ds:0x40ee points at. Runs the live w2c_sendComputerHeroAssault;
   returns 0 as the original does. */
int16_t w2c_sendComputerHeroAssaultBlock(int16_t slot, const uint8_t *targets, const uint8_t *side,
                                         const uint8_t *types, uint8_t *armies, const uint8_t *cities,
                                         const uint8_t *items, const uint8_t *sites, uint8_t *state,
                                         const uint8_t *armyCount, const uint8_t *levels, const uint8_t *units,
                                         uint8_t *modes, uint8_t *multiple, uint8_t *preview, const uint8_t *turn,
                                         const uint8_t *flag124, const uint8_t *ai);
#endif
