#ifndef WARLORDS2_DELUXE_DLANE16_RELIEF_H
#define WARLORDS2_DELUXE_DLANE16_RELIEF_H

#include "dlane16_terrain.h"

/* dlane16_hills.c */
void w2d_rmCreateHills(uint8_t *ws, uint32_t *seed);
void w2d_rmTidyMountains(uint8_t *ws, uint32_t *seed);
void w2d_rmPutHillsAroundMountains(uint8_t *ws);
void w2d_rmCreateHillPoints(uint8_t *ws, uint32_t *seed);
void w2d_rmCreateMountainPoints(uint8_t *ws, uint32_t *seed);
void w2d_rmJoinMountainsAndHills(uint8_t *ws, uint32_t *seed);
void w2d_rmApplyJoins(uint8_t *ws, uint32_t *seed);

/* dlane16_ridges.c */
void w2d_rmSingleMountain(uint8_t *ws, uint32_t *seed, W2DPoint at);
void w2d_rmSingleHill(uint8_t *ws, uint32_t *seed, W2DPoint at);
void w2d_rmRangeMountain(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to);
void w2d_rmRangeHill(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to);
void w2d_rmJoinHillsWithCrookedLine(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to, int16_t width, int16_t type);

/* dlane16_woods.c */
void w2d_rmCreateForest(uint8_t *ws, uint32_t *seed);
void w2d_rmHowMuchForest(uint8_t *ws);
int16_t w2d_rmEnoughForest(const uint8_t *ws);
void w2d_rmGenerateNewForest(uint8_t *ws, uint32_t *seed);
void w2d_rmTidyForest(uint8_t *ws, uint32_t *seed);
void w2d_rmCreateMarsh(uint8_t *ws, uint32_t *seed);
void w2d_rmGrowMarsh(uint8_t *ws, uint32_t *seed, W2DPoint at);
void w2d_rmNewMarsh(uint8_t *ws, uint32_t *seed);

#endif
