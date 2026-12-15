#ifndef WARLORDS2_CLASSIC_PILOT_AB4_H
#define WARLORDS2_CLASSIC_PILOT_AB4_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_r.h"
#include "random.h"

/* Round 6, agent ab, batch 4: block-form versions of the older turn-model rebuilds. Globals are passed as
   pointers to blocks with the original byte layout; a global that holds a memory handle or a far pointer is
   passed as its cell (uint8_t **), as in block_hooks.h. cities is the block at 3c04:0x157d unless the
   comment says 0x157b (its count word first, records of 0x41 bytes from +2). */

/* Original callees without a block-form rebuild (hooks in pilot_ab4h.c), reached with the original's arguments. */
W2C_CALLEE(uint32_t, w2c_armiesAtTileBlocksab4, (int16_t x, int16_t y, int16_t *count));
W2C_CALLEE(void, w2c_uiHideMouseBlocksab4, (void));
W2C_CALLEE(void, w2c_uiShowMouseBlocksab4, (void));
W2C_CALLEE(void, w2c_uiRefreshRegionBlocksab4, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_cityDialogRefreshBlocksab4, (int16_t arg));
W2C_CALLEE(void, w2c_cityDialogMapBlocksab4, (void));
W2C_CALLEE(void, w2c_cityDialogButtonsBlocksab4, (void));
W2C_CALLEE(void, w2c_cityDialogShowBlocksab4, (int16_t mode, int16_t x, int16_t y));
W2C_CALLEE(int16_t, w2c_nearestCityBlocksab4, (int16_t x, int16_t y, int16_t side, int16_t flag));
W2C_CALLEE(int16_t, w2c_deliveryDestinationBlocksab4, (int16_t x, int16_t y));
W2C_CALLEE(void, w2c_soundSplashBlocksab4, (void));
W2C_CALLEE(void, w2c_standardPlacedRedrawBlocksab4, (void));
W2C_CALLEE(void, w2c_standardPlacedFinishBlocksab4, (void));
W2C_CALLEE(void, w2c_stopMissingStandardVectorsBlocksab4, (void));
W2C_CALLEE(int16_t, w2c_armyCanArriveBlocksab4, (int16_t type, int16_t x, int16_t y));
W2C_CALLEE(void, w2c_releaseArmyBlocksab4, (uint8_t *army));
W2C_CALLEE(int16_t, w2c_standardPlantedAtBlocksab4, (int16_t side, int16_t *x, int16_t *y));
W2C_CALLEE(int16_t, w2c_cityAtBlocksab4, (int16_t x, int16_t y));
W2C_CALLEE(uint32_t, w2c_cityProduceArmyBlocksab4, (int16_t index, int16_t x, int16_t y, int16_t vector));

/* 6f8c:0bff: finds a tile at or beside the city with room for another army (fewer than 8). */
int16_t w2c_cityFreeTileBlock(W2cRandom *r, int16_t city, int16_t nearby, int16_t *x, int16_t *y,
                              const uint8_t *cities, const uint8_t *deltas, const uint8_t *terrain,
                              const uint8_t *armies, const uint8_t *armyCount, uint8_t *list);
/* 7087:00ff and 7087:0185: set or stop the selected city's production (ds:0xe98 city, ds:0xe9e unit). */
void w2c_applyCityProductionChoiceBlock(uint8_t *cities, const uint8_t *selectedCity, const uint8_t *selectedUnit);
void w2c_stopCityProductionBlock(uint8_t *cities, const uint8_t *selectedCity, uint8_t *selectedUnit);
/* 7087:0410: lists (sources, count) the cities vectoring to the destination. cities is the 0x157b block. */
void w2c_citiesVectoringToBlock(int16_t destination, int16_t *sources, int16_t *count, const uint8_t *side,
                                const uint8_t *cities);
/* 7087:028b: a click on the map in the city dialog. keyFlags is the BIOS byte 0000:0417, busy ds:0xe94. */
void w2c_handleCityDeliveryClickBlock(int16_t x, int16_t y, int16_t button, const uint8_t *keyFlags,
                                      const uint8_t *busy, const uint8_t *selectedCity, const uint8_t *side,
                                      uint8_t *cities);
/* 7087:14ac, 7715:0000, 7087:1299: army-type table (handle ds:0xe88, far pointer ds:0x447c, 29 records of 62 bytes). */
void w2c_armytypeLookupBlock(int16_t id, uint8_t *out, uint8_t **handle, uint8_t **pointer);
void w2c_buildArmyMoveFlagsBlock(uint8_t *flags, uint8_t **handle, uint8_t **pointer);
void w2c_buyProductionTypeBlock(int16_t city, int16_t slot, int16_t typeIndex, uint8_t **handle,
                                uint8_t **pointer, uint8_t *cities, uint8_t *sides, const uint8_t *side);
/* 7563:04f1: adds hero experience (hero flag bytes at 3c04:0x5e3). */
void w2c_addHeroExperienceBlock(const uint8_t *army, int16_t amount, uint8_t *heroFlags);
/* pilot_ab4b.c. */
void w2c_dropHeroItemBlock(const uint8_t *pos, int16_t item, const uint8_t *terrain, const uint8_t *terrainTable,
                           uint8_t *items, const uint8_t *currentSide, const uint8_t *sideTypes,
                           const uint8_t *humanOverride);
void w2c_listHeroInventoryBlock(int16_t mode, int16_t x, int16_t y, const uint8_t *army, uint8_t *count,
                                uint8_t *names, uint8_t *list, const uint8_t *items, const uint8_t *armyCount,
                                const uint8_t *armies);
void w2c_plantStandardBlock(uint8_t **armyCell, const uint8_t *terrainTable, const uint8_t *terrain, uint8_t *flags,
                            uint8_t *items, const uint8_t *side, uint8_t *count, uint8_t *names, uint8_t *list,
                            const uint8_t *armyCount, const uint8_t *armies);
/* pilot_ab4c.c: 6f8c:0000, the side's production step; returns the number of events recorded. */
int16_t w2c_doSideProductionBlock(W2cRandom *r, uint8_t **recHandle, uint8_t **recPointer, const uint8_t *side,
                                  uint8_t *armyCount, uint8_t *armies, uint8_t *cities, const uint8_t *sides,
                                  const uint8_t *deltas, uint8_t *terrain, const uint8_t *enhanced,
                                  const uint8_t *items, const uint8_t *flags, const uint8_t *traits,
                                  const uint8_t *classes, const uint8_t *classOk, uint8_t *list);
W2C_CALLEE(void, w2c_setupRandomSitesBlocksab4, (void));
W2C_CALLEE(void, w2c_setupCapitalsBlocksab4, (void));
W2C_CALLEE(void, w2c_newWorldStepABlocksab4, (void));
W2C_CALLEE(void, w2c_newWorldStepBBlocksab4, (void));
W2C_CALLEE(void, w2c_newWorldStepCBlocksab4, (void));
W2C_CALLEE(void, w2c_setupGarrisonsBlocksab4, (void));
W2C_CALLEE(void, w2c_newWorldViewBlocksab4, (int16_t side));
W2C_CALLEE(void, w2c_newWorldFileStepBlocksab4, (void));
W2C_CALLEE(void, w2c_diplomacyInitBlocksab4, (void));
/* pilot_ab4d.c: 79fa:0000, the start of a new world. */
void w2c_startNewWorldBlock(W2cRandom *r, const uint8_t *types, uint8_t *st, uint8_t *armies, uint8_t *terrain,
                            uint8_t *flags, uint8_t *selection, uint8_t *groups, uint8_t *rolls, uint8_t *oneHuman,
                            uint8_t *moveFlags, uint8_t **typeHandle, uint8_t **typePointer);
#endif
