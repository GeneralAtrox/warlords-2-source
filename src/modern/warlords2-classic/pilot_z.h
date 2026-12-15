#ifndef WARLORDS2_CLASSIC_PILOT_Z_H
#define WARLORDS2_CLASSIC_PILOT_Z_H
#include <stdint.h>

#include "block_hooks.h"

/* Block forms of older rebuilds: globals are pointers to blocks with the original byte layout. Records:
   army 0x16 bytes from 2e1d:0x8880, city 0x41 bytes from 3c04:0x157d (count word at 0x157b), site 0x1f bytes
   from 3c04:0x811 (count at 0x80f), item 0x1d bytes from 3c04:0xce0. */
void w2c_addArmyStrengthBlock(uint8_t *army, int8_t amount);
void w2c_releaseArmyBlock(uint8_t *army);
int16_t w2c_getCityAtBlock(int16_t x, int16_t y, const uint8_t *cities);
int16_t w2c_siteAtBlock(int16_t x, int16_t y, const uint8_t *sites);
void w2c_countCitiesOwnedBlock(const uint8_t *cities, uint8_t *counts);
void w2c_computeUpkeepBlock(const uint8_t *armyCount, const uint8_t *armies, uint8_t *upkeep);
int16_t w2c_sideGoldPerCityBlock(int16_t side, const uint8_t *armyCount, uint8_t *armies, uint8_t *itemCount,
                                 uint8_t *itemIds, uint8_t *items, uint8_t *names);
int16_t w2c_heroDoubleMoveItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items,
                                     const uint8_t *armies, uint8_t *names);
int16_t w2c_heroBattleItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items);
int16_t w2c_heroCommandItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items);
#endif
