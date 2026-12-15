#ifndef WARLORDS2_CLASSIC_PILOT_AB3_H
#define WARLORDS2_CLASSIC_PILOT_AB3_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Round 6, agent ab3: block forms of the land-battle functions at 67cc:0000..2274 and 6d51:1244. Globals are
   pointers to blocks with the original byte layout (army 0x16 bytes from 2e1d:0x8880, city 0x41 bytes from
   3c04:0x157d with its count word at 0x157b, item 0x1d bytes from 3c04:0xcfd, battle record from ds:0x41fa);
   callees without a block-form rebuild run as originals (block_hooks.h). */

static inline uint16_t w3Word(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static inline int16_t w3SWord(const uint8_t *block, uint16_t at)
{
    return (int16_t)w3Word(block, at);
}

static inline void w3Put(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)((uint16_t)value >> 8);
}

/* 1.02 6d51:1244. history is the block at ds:0x13e3 (43 bytes a side). */
void w2c_recordBattleHistoryBlock(int16_t side, int8_t priority, int16_t detail, int16_t city, const uint8_t *name,
                                  uint8_t *history);
/* 1.02 67cc:16cd. */
void w2c_dropDeadHeroItemsBlock(int16_t h, int16_t x, int16_t y, uint8_t *heroActive, const uint8_t *tiles,
                                const uint8_t *classes, const uint8_t *side, uint8_t *itemCount, uint8_t *itemIds,
                                uint8_t *items, uint8_t *cities, const uint8_t *armies, uint8_t *names);
/* 1.02 67cc:1aff. */
void w2c_recordBattleLossesBlock(const uint8_t *battle, uint8_t *losses, const uint8_t *traits, uint8_t *itemCount,
                                 uint8_t *itemIds, uint8_t *armies);
/* 1.02 67cc:2274 (medal after a won battle). group is the block at ds:0x5e3e (8 far army pointers, then the
   far pointer of the selected hero at +0x20), traits ds:0x45c8, armyCount abs 3c04:0x181, side 3c04:0x110,
   battle ds:0x41fa, sideTypes 3c04:0xd0, armies the army block. */
void w2c_checkRegularMedalsBlock(W2cRandom *r, int16_t won, const uint8_t *group, const uint8_t *traits,
                                 const uint8_t *armyCount, const uint8_t *side, const uint8_t *battle,
                                 const uint8_t *sideTypes, uint8_t *armies);
/* 1.02 67cc:20a8 (war declared by an attack on a city). history is the block at 3c04:0x13e3 including the
   diplomacy bytes (+0x158); addressZero the bytes at 0000:0000; encounter ds:0x415c, map the tile map at 2e1d:0, score the 8 words at 3c04:0x10e3. */
void w2c_declareCityWarBlock(W2cRandom *r, const uint8_t *encounter, const uint8_t *map, const uint8_t *side,
                             const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *visible,
                             uint8_t *score, uint8_t *history, const uint8_t *addressZero);
/* 1.02 67cc:0a6b (after_battle). Blocks: battle ds:0x41dd (0x189 bytes), group ds:0x5dea (0x7c bytes: city counts,
   group count +0x14, group pointers +0x54, selected hero +0x74, leader +0x78), map 2e1d:0, armies 2e1d:0x8880,
   armyCount/side/sideTypes/classes/sides/heroNames at 3c04:0x181/0x110/0xd0/0x710/0x185/0x223, defaultName
   ds:0xd12, history 3c04:0x13e3, losses 3c04:0x1163, traits ds:0x45c8, itemCount ds:0x482e, itemIds ds:0x4bfc,
   items 3c04:0xcfd, cities 3c04:0x157b, heroActive 3c04:0x543. Returns 0x21 when a city was taken, else 1. */
int16_t w2c_applyBattleOutcomeBlock(int16_t won, int16_t x, int16_t y, uint8_t *battle, uint8_t *group, uint8_t *map,
                                    uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                    const uint8_t *sideTypes, const uint8_t *classes, uint8_t *sides,
                                    const uint8_t *heroNames, const uint8_t *defaultName, uint8_t *history,
                                    uint8_t *losses, const uint8_t *traits, uint8_t *itemCount, uint8_t *itemIds,
                                    uint8_t *items, uint8_t *cities, uint8_t *heroActive);
#endif
