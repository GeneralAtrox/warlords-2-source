#ifndef WARLORDS2_CLASSIC_PILOT_A_H
#define WARLORDS2_CLASSIC_PILOT_A_H
#include <stdint.h>
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout. */
int16_t w2c_chebyshevDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void w2c_stepCellsTowardLimits(int16_t limitX, int16_t limitY, int16_t *x, int16_t *y);
int16_t w2c_isComputerTurn(const uint8_t *currentSide, const uint8_t *sideTypes, const uint8_t *humanOverride);
void w2c_copyFiveByteRecords(const uint8_t *src, uint8_t *dst, int16_t count, int16_t unused,
                             int16_t srcStride, int16_t dstStride);
int16_t w2c_armyOfTypeAtTile(const uint8_t *armyCount, const uint8_t *armies, int16_t x, int16_t y, int16_t type);
void w2c_rollSideStartValues(W2cRandom *r, uint8_t *sides);
int16_t w2c_neighbourTerrain(int16_t x, int16_t y, int16_t *out, const uint8_t *deltas,
                             const uint8_t *terrainTable, const uint8_t *flags, const uint8_t *terrain);
void w2c_findFlaggedNeighbour(int16_t army, int16_t x, int16_t y, int16_t *state, int16_t *outX, int16_t *outY,
                              const uint8_t *armies, const uint8_t *flags);
#endif
