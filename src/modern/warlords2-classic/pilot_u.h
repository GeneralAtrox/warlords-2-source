#ifndef WARLORDS2_CLASSIC_PILOT_U_H
#define WARLORDS2_CLASSIC_PILOT_U_H
#include <stdint.h>

#include "pilot_r.h"
#include "random.h"

/* Round 4, agent u. Globals are passed as pointers to blocks with the original byte layout; dice go through
   W2C_ROLL (pilot_r.h) and the mini-map cell and map distance are the rebuilt callees of pilot_p.c. */

/* ws is the workspace block (far pointer at ds:0x3f8a): colour words at +0, neighbour deltas at +0xbc, map
   tiles at +0x6120 (rows of 0x70). miniMapOn is the word at ds:0x26c2, miniTerrain the mini-map segment. */
void w2c_smoothMapTerrain(W2cRandom *r, const uint8_t *miniMapOn, const uint8_t *miniTerrain, uint8_t *ws);
void w2c_placeRandomCitySite(W2cRandom *r, const uint8_t *offsets, uint8_t *cityCount, uint8_t *cities,
                             const uint8_t *miniMapOn, const uint8_t *miniTerrain, uint8_t *ws);
int16_t w2c_pickSpacedCityCandidate(W2cRandom *r, uint8_t *table, int16_t count, const uint8_t *cityCount,
                                    const uint8_t *cities);
int16_t w2c_pickNearbyCitySite(W2cRandom *r, int16_t army, uint8_t *outX, uint8_t *outY, const uint8_t *map,
                               const uint8_t *tileKinds, const uint8_t *cityCount, const uint8_t *cities,
                               const uint8_t *ai);
void w2c_scatterTerrainAroundPoint(W2cRandom *r, int16_t x, int16_t y, const uint8_t *miniMapOn,
                                   const uint8_t *miniTerrain, uint8_t *ws);
#endif
