#ifndef WARLORDS2_CLASSIC_PILOT_W_H
#define WARLORDS2_CLASSIC_PILOT_W_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout. workspace is the block the far
   pointer at ds:0x3f8a (451b:002a) points at; miniMapOn is the word at ds:0x26c2 and terrain the map-segment
   terrain bytes, both read by the mini-map cell redraw. */
void w2c_randomMapGrowTileFourPatch(W2cRandom *r, uint8_t *workspace, const uint8_t *miniMapOn,
                                    const uint8_t *terrain);
void w2c_randomMapSmoothHighlands(W2cRandom *r, uint8_t *workspace, const uint8_t *miniMapOn,
                                  const uint8_t *terrain);
void w2c_randomMapSeedTileFive(W2cRandom *r, uint8_t *workspace, const uint8_t *miniMapOn,
                               const uint8_t *terrain);
void w2c_randomMapSmoothTileFiveToSix(uint8_t *workspace, const uint8_t *miniMapOn, const uint8_t *terrain);
int16_t w2c_pickFarthestSiteIndex(W2cRandom *r, uint8_t *sites, const uint8_t *cityBlock);
#endif
