#ifndef WARLORDS2_CLASSIC_PILOT_Z5_H
#define WARLORDS2_CLASSIC_PILOT_Z5_H
#include <stdint.h>
#include "random.h"

#include "block_hooks.h"

/* Block forms of the computer-player plan functions. `ai` is the AI block (the far pointer at ds:0x40ee),
   `cities` the city block at 3c04:0x157b (count word, then 0x41-byte records), `side` the current side word
   (3c04:0x110), `types` the army-type table at ds:0x45c4 (6-byte records), `armyCount` the word at 3c04:0x181,
   `armies` the army block at 2e1d:0x8880, `map` the tile block at 2e1d:0 (0xe0 bytes a row) and `cls` the
   terrain class table at 3c04:0x710. */
int16_t w2c_canSupplyPlanBlock(int16_t city, int16_t third, const uint8_t *ai);
int16_t w2c_armySlotForPlanBlock(int16_t edition, int16_t city, int16_t *slot, const uint8_t *cities, const uint8_t *ai,
                                 const uint8_t *types, const uint8_t *side, const uint8_t *enhanced);
void w2c_selectPlanSuppliersBlock(int16_t plan, uint8_t *ai, const uint8_t *cities, const uint8_t *side,
                                  const uint8_t *types, const uint8_t *enhanced);
void w2c_collectComputerHeroesBlock(uint8_t *out, uint8_t *ai, const uint8_t *armyCount, uint8_t *armies,
                                    const uint8_t *map, const uint8_t *cls, const uint8_t *cities,
                                    const uint8_t *sites, const uint8_t *side, const uint8_t *items,
                                    uint8_t *itemCount, uint8_t *itemIds, uint8_t *itemNames);
void w2c_initComputerPlayerBlock(W2cRandom *r, int16_t player, uint8_t *ai, const uint8_t *cities,
                                 const uint8_t *flags,
                                 const uint8_t *modes);
void w2c_resumeComputerScoutsBlock(uint8_t *ai, const uint8_t *cities, const uint8_t *side,
                                   const uint8_t *armyCount, uint8_t *armies, const uint8_t *types);
void w2c_rescueStrandedArmiesBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                   const uint8_t *map, const uint8_t *cls, const uint8_t *cities);
void w2c_reviewStrandedArmiesBlock(int16_t edition, const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                   const uint8_t *map, const uint8_t *cls);
#endif
