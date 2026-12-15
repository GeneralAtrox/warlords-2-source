#ifndef WARLORDS2_CLASSIC_PILOT_AB1_H
#define WARLORDS2_CLASSIC_PILOT_AB1_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Round 6, agent ab1. Block forms of the older city-region and city-choice rebuilds. Globals are passed as pointers
   to blocks with the original byte layout; memory handles and original callees follow block_hooks.h. */

/* Callees without a block-form rebuild, reached with the original's own arguments. */
W2C_CALLEE(int16_t, w2c_cityApproachCostBlocksAb1, (int16_t city, int16_t *outX, int16_t *outY, uint8_t *path,
                                                    int16_t flag));
W2C_CALLEE(int16_t, w2c_estimateCityAttackBlocksAb1, (int16_t x, int16_t y));
W2C_CALLEE(void, w2c_setTerrainBlocksAb1, (int16_t side, int16_t flag));
W2C_CALLEE(void, w2c_progressBarBlocksAb1, (int16_t percent));
W2C_CALLEE(int16_t, w2c_armytypeStatsPriceBlocksAb1,
           (int16_t type, int16_t *a, int16_t *b, int16_t *c, int16_t *d, int16_t *e));
W2C_CALLEE(void, w2c_buyProductionTypeBlocksAb1, (int16_t city, int16_t slot, int16_t row));
W2C_CALLEE(void, w2c_frontEndStepBlocksAb1, (void));
W2C_CALLEE(void, w2c_frontEndShowBlocksAb1, (void));
W2C_CALLEE(void, w2c_frontEndSettingUpBlocksAb1, (void));
W2C_CALLEE(void, w2c_frontEndDoneBlocksAb1, (void));
W2C_CALLEE(void, w2c_lockSharedAiBlocksAb1, (void));
W2C_CALLEE(uint32_t, w2c_lockSideAiFarAb1, (int16_t side));
W2C_CALLEE(int16_t, w2c_readFileFarAb1, (int16_t fd, uint32_t buffer, uint16_t count));
W2C_CALLEE(void, w2c_clearStorePathsBlocksAb1, (void));

int16_t w2c_replacementProductionSlotBlock(int16_t city, const uint8_t *cities, const uint8_t *unitTable);
int16_t w2c_visibleNearArmyBlock(int16_t x, int16_t y, const uint8_t *flags);
int16_t w2c_nearestRegionCityBlock(int16_t x, int16_t y, int16_t region, const uint8_t *cities,
                                   const uint8_t *terrain, const uint8_t *classes);
int16_t w2c_selectCityNeighboursBlock(int16_t city, uint8_t *neighbours, uint8_t *costs, const uint8_t *pathReady,
                                      uint8_t **pathHandle, uint8_t **pathPointer, const uint8_t *cities);
int16_t w2c_chooseAlternateCityBlock(int16_t x, int16_t y, int16_t war, const uint8_t *pathReady,
                                     uint8_t **pathHandle, uint8_t **pathPointer, const uint8_t *side,
                                     const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                                     const uint8_t *diplomacy, const uint8_t *ai, const uint8_t *scan);
int16_t w2c_rerouteCityAssaultBlock(W2cRandom *r, int16_t city, int16_t x, int16_t y, const uint8_t *leader,
                                    const uint8_t *scan, const uint8_t *levels, const uint8_t *pathReady,
                                    uint8_t **pathHandle, uint8_t **pathPointer, const uint8_t *side,
                                    const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                                    const uint8_t *diplomacy, const uint8_t *ai);
void w2c_buyFlyingProductionBlock(int16_t city, const uint8_t *side, uint8_t *sides, uint8_t *cities,
                                  const uint8_t *unitTable, uint8_t *ai, const uint8_t *recs);
void w2c_buildCityNeighboursBlock(uint8_t *side, const uint8_t *pathReady, uint8_t **pathHandle,
                                  uint8_t **pathPointer, uint8_t *cities, uint8_t *terrain, uint8_t *ai);
void w2c_allocateCityRegionsBlock(W2cRandom *r, uint8_t *side, const uint8_t *levels, const uint8_t *active,
                                  const uint8_t *sides, const uint8_t *pathReady, uint8_t **pathHandle,
                                  uint8_t **pathPointer, uint8_t *cities, uint8_t *terrain,
                                  const uint8_t *classes, uint8_t *ai);
void w2c_readSavedOpponentsBlock(int16_t fd, const uint8_t *sharedPointer);
#endif
