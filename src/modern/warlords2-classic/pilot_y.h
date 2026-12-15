#ifndef WARLORDS2_CLASSIC_PILOT_Y_H
#define WARLORDS2_CLASSIC_PILOT_Y_H
#include <stdint.h>
#include "block_hooks.h"
#include "random.h"

/* Block forms of the movement path-finder set-up and cache (1555:xxxx). Globals are pointers to blocks with
   the original byte layout; a handle global is uint8_t ** (block_hooks.h). `move` is the 12-byte move record
   (from x,y at +0,+2; to x,y at +4,+6; words at +8 and +0xa; the far pointer to the path at +0xc is passed as
   its own `path` argument). */
void w2c_clearStoreBlock(int16_t slot, uint8_t **cacheHandle, uint8_t **cache);
void w2c_clearStorePathsBlock(const uint8_t *ready, uint8_t **cacheHandle, uint8_t **cache);
void w2c_setMoveMemoryBlock(uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t *ready,
                            uint8_t **cache);
int16_t w2c_onStorePathBlock(int16_t x, int16_t y, int16_t slot, const uint8_t *cache);
int16_t w2c_checkThisStoreBlock(const uint8_t *move, uint8_t *path, int16_t slot, uint8_t *cache);
int16_t w2c_checkStoreBlock(const uint8_t *move, uint8_t *path, int16_t full, uint8_t **cacheHandle,
                            uint8_t **cache, uint8_t **gridHandle, uint8_t **grid);
void w2c_setStorePathBlock(int16_t distance, const uint8_t *move, const uint8_t *path, int16_t full,
                           uint8_t **cacheHandle, uint8_t **cache);
int16_t w2c_inPortCityBlock(int16_t x, int16_t y, const uint8_t *tiles, const uint8_t *classes,
                            const uint8_t *portDirs);
void w2c_resetLegalBlock(const uint8_t *move, int16_t entering, uint8_t *flag1de, uint8_t *marked, uint8_t *terrain,
                         const uint8_t *tiles, const uint8_t *classes, const uint8_t *cityCount,
                         const uint8_t *cities, const uint8_t *side, const uint8_t *fill, const uint8_t *dx,
                         const uint8_t *dy, const uint8_t *portDirs, const uint8_t *randomMap);
void w2c_setLegalBlock(const uint8_t *move, const uint8_t *hiddenMap, uint8_t *terrain, uint8_t *weights,
                       uint8_t *seaPenalty, const uint8_t *tiles, const uint8_t *classes, const uint8_t *seen,
                       const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                       uint8_t *flag1de, uint8_t *marked, const uint8_t *cityCount, const uint8_t *cities,
                       const uint8_t *fill, const uint8_t *dx, const uint8_t *dy, const uint8_t *portDirs);
void w2c_setTerrainBlock(int16_t player, int16_t forced, uint8_t *ready, uint8_t *lastPlayer, uint8_t *randomMap,
                         uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t **grid,
                         uint8_t **terrain, uint8_t **cache, const uint8_t *tiles, const uint8_t *classes,
                         const uint8_t *seen, const uint8_t *randomCosts, const uint8_t *costs,
                         const uint8_t *cityCount, const uint8_t *cities, const uint8_t *portDirs);
void w2c_markArmyTileBlock(const uint8_t *pos, uint8_t *tiles);
uint8_t *w2c_allocateArmyBlock(uint8_t *armies, uint8_t *armyCount, const uint8_t *side);
#ifdef W2C_COMPARE
uint32_t w2c_allocateArmyBlockFar(uint8_t *armies, uint8_t *armyCount, const uint8_t *side);
#endif
int16_t w2c_citySlotOfTypeBlock(int16_t city, int16_t type, const uint8_t *cities);
int16_t w2c_cityIsBuildingBlock(int16_t city, const uint8_t *cities);
void w2c_vectorCityToBlock(int16_t city, int16_t target, uint8_t *cities);
int16_t w2c_itemReservedBlock(uint16_t kindAndAmount);
int16_t w2c_mapScrollDirectionBlock(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void w2c_clearFogTilesBlock(uint8_t *cache);
void w2c_invalidateMapDisplayBlock(uint8_t *flag);
void w2c_rememberMapDisplayBlock(uint8_t *view);
int16_t w2c_setCityProductionBlock(int16_t index, int16_t type, int16_t vectorFlag, int16_t target,
                                   uint8_t *cities, const uint8_t *side, const uint8_t *sides);
int16_t w2c_bestProductionForBlock(int16_t index, int16_t mode, int16_t target, int16_t inspect, uint8_t *cities,
                                   const uint8_t *side, const uint8_t *sides, const uint8_t *enhanced,
                                   const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                                   const uint8_t *movementWeight);
uint8_t *w2c_cityProduceArmyBlock(int16_t index, int16_t x, int16_t y, int16_t vector, uint8_t *cities,
                                  uint8_t *armies, uint8_t *armyCount, const uint8_t *side, const uint8_t *enhanced,
                                  uint8_t *tiles);
#ifdef W2C_COMPARE
uint32_t w2c_cityProduceArmyBlockFar(int16_t index, int16_t x, int16_t y, int16_t vector, uint8_t *cities,
                                     uint8_t *armies, uint8_t *armyCount, const uint8_t *side,
                                     const uint8_t *enhanced, uint8_t *tiles);
#endif
void w2c_produceGarrisonBlock(int16_t index, uint8_t *cities, uint8_t *armies, uint8_t *armyCount,
                              const uint8_t *side, const uint8_t *enhanced, uint8_t *tiles);
void w2c_doNeutralProductionBlock(const uint8_t *turnWord, const uint8_t *cityCount, uint8_t *cities,
                                  uint8_t *tiles, const uint8_t *classes,
                                  uint8_t *armies, uint8_t *armyCount, const uint8_t *side, const uint8_t *sides,
                                  const uint8_t *enhanced, const uint8_t *traits, const uint8_t *timeWeight,
                                  const uint8_t *strengthWeight, const uint8_t *movementWeight, uint8_t *tileList);
void w2c_loadSideExplorationBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *side, uint8_t *seen);
void w2c_saveSideExplorationBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *side, const uint8_t *active,
                                  const uint8_t *types, uint8_t *seen);
int16_t w2c_hiddenNeighbourMaskBlock(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *dx, const uint8_t *dy,
                                     const uint8_t *seen);
void w2c_initSeenBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *hidden, uint8_t *seen, uint8_t *cache,
                       const uint8_t *cityCount, const uint8_t *cities);
int16_t w2c_revealComputerSearchStepBlock(int16_t unused, int16_t x, int16_t y, const uint8_t *hidden,
                                          const uint8_t *tiles, const uint8_t *classes, const uint8_t *scan,
                                          uint8_t *seen);
void w2c_updateFogTilesBlock(int16_t x, int16_t y, const uint8_t *hidden, const uint8_t *viewport,
                             const uint8_t *flag, uint8_t *counter, uint8_t *cache, const uint8_t *seen,
                             const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy);
void w2c_fillVisibilityGapsBlock(uint8_t *flag, const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy,
                                 uint8_t *seen);
void w2c_skipUnchangedMapSquaresBlock(uint8_t *view);
void w2c_pickUpHeroItemBlock(const uint8_t *rec, int16_t index, const uint8_t *armies, const uint8_t *armyCount,
                             uint8_t *sites, uint8_t *seen);
void w2c_markRichSitesBlock(W2cRandom *r, const uint8_t *siteCount, uint8_t *sites, const uint8_t *flag);
void w2c_refreshPlanSuppliersBlock(const uint8_t *cityCount, uint8_t *cities, const uint8_t *side, uint8_t *ai,
                                   const uint8_t *types, const uint8_t *enhanced);
void w2c_setupGarrisonsBlock(const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles, const uint8_t *classes,
                             const uint8_t *turn, const uint8_t *modes, uint8_t *armies, uint8_t *armyCount,
                             const uint8_t *side, const uint8_t *sides, const uint8_t *enhanced,
                             const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                             const uint8_t *movementWeight, const uint8_t *round);
int16_t w2c_makeCityRuinsBlock(int16_t x, int16_t y, const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles);
uint8_t *w2c_createAllyArmyBlock(int16_t type, int16_t x, int16_t y, const uint8_t *side, uint8_t *tiles,
                                 uint8_t *armies, uint8_t *armyCount, uint8_t *scratch);
#ifdef W2C_COMPARE
uint32_t w2c_createAllyArmyBlockFar(int16_t type, int16_t x, int16_t y, const uint8_t *side, uint8_t *tiles,
                                    uint8_t *armies, uint8_t *armyCount, uint8_t *scratch);
#endif
void w2c_computerProductionBlock(const uint8_t *hidden, const uint8_t *cityCount, uint8_t *cities,
                                 const uint8_t *side, uint8_t *sides, uint8_t *ai, const uint8_t *low,
                                 const uint8_t *high, const uint8_t *turn, const uint8_t *enhanced,
                                 const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                                 const uint8_t *movementWeight, const uint8_t *terrain, const uint8_t *classes,
                                 const uint8_t *links, const uint8_t *recs);
void w2c_initializeMapSquaresBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *tiles,
                                   const uint8_t *table);
void w2c_constructItemDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *sites, const uint8_t *seen);
void w2c_constructMovePathDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *leader,
                                    const uint8_t *route, const uint8_t *count, const uint8_t *start,
                                    const uint8_t *split);
void w2c_constructTerrainDataBlock(uint8_t *view, int16_t fogY, const uint8_t *hidden, const uint8_t *viewport,
                                   const uint8_t *flag, uint8_t *counter, uint8_t *cache, const uint8_t *seen,
                                   const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy,
                                   const uint8_t *tiles);
void w2c_constructArmyDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *armies,
                                const uint8_t *armyCount, const uint8_t *tiles, const uint8_t *table,
                                const uint8_t *leader);
#endif
