#ifndef WARLORDS2_CLASSIC_PILOT_Z3_H
#define WARLORDS2_CLASSIC_PILOT_Z3_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Block forms of older rebuilds (agent z3, round 5): globals are pointers to blocks with the original byte layout.
   cities: the block at 3c04:0x157b (count word, then 0x41-byte records); map: tile pairs at 2e1d:0 (0xe0 bytes a row);
   terrainClass: 3c04:0x710; items: 3c04:0xce0 (0x1d-byte records); flags: map flag bytes at 29d9:0. */
int16_t w2c_armyCanArriveBlock(int16_t type, int16_t x, int16_t y, const uint8_t *side, const uint8_t *cities,
                               const uint8_t *map, const uint8_t *terrainClass, const uint8_t *typeFlags,
                               const uint8_t *classOk);
int16_t w2c_combatTerrainClassBlock(int16_t x, int16_t y, const uint8_t *map, const uint8_t *terrainClass);
int16_t w2c_standardPlantedAtBlock(int16_t item, uint8_t *outX, uint8_t *outY, const uint8_t *items,
                                   const uint8_t *flags);
void w2c_stopMissingStandardVectorsBlock(const uint8_t *side, uint8_t *cities, const uint8_t *items,
                                         const uint8_t *flags);
void w2c_selectCityProductionSlotBlock(int16_t slot, const uint8_t *chosenCity, const uint8_t *cities,
                                       uint8_t *chosenType);
void w2c_sortCityProductionBlock(int16_t city, uint8_t *cities, const uint8_t *armyTable);
void w2c_resetScenarioCitiesBlock(uint8_t *cities);
void w2c_startAIBlock(uint8_t *tables);
void w2c_scoreDiplomacyBlock(W2cRandom *r, const uint8_t *side, const uint8_t *relations, uint8_t *scores);
void w2c_claimNearbyRegionBlock(const uint8_t *side, const uint8_t *sides, uint8_t *cities, const uint8_t *map,
                                const uint8_t *terrainClass, const uint8_t *ownerFlags);
#endif
