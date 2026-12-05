#ifndef WARLORDS2_CLASSIC_PILOT_S_H
#define WARLORDS2_CLASSIC_PILOT_S_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout; original callees follow
   block_hooks.h. */

void w2c_markTilesNearTerrain6(uint8_t *workspace, const uint8_t *miniMapOn, const uint8_t *terrain);
int16_t w2c_pickDistantSitePair(W2cRandom *r, uint8_t *selection, uint8_t *firstOut,
                                uint8_t *secondOut, const uint8_t *sites);
void w2c_convertTile2NearTypes5To7(uint8_t *workspace, const uint8_t *miniMapOn, const uint8_t *terrain);
void w2c_sageBuildOfferList(const uint8_t *world, const uint8_t *sagePosition,
                            const uint8_t *specialNames, uint8_t *offers);
int16_t w2c_nearestListedPointDistance(const uint8_t *locations, int16_t x, int16_t y);
void w2c_markNearbyLocations(uint8_t *flags, int16_t x, int16_t y, const uint8_t *world);
int16_t w2c_nearestTerrainClassTenDistance(int16_t x, int16_t y, int16_t ownerFilter,
                                           const uint8_t *tiles, const uint8_t *terrainClasses,
                                           const uint8_t *records);
void w2c_expandTerrainFive(uint8_t *colours, const uint8_t *miniMapOn, const uint8_t *terrain);
void w2c_findNearestVisibleArmyTarget(int16_t slot, uint8_t *selection, const uint8_t *records,
                                      const uint8_t *visibility, const uint8_t *map,
                                      const uint8_t *terrainClasses, const uint8_t *cityCount,
                                      const uint8_t *cities, const uint8_t *ownerBeforeCities,
                                      const uint8_t *currentSide);
#endif
