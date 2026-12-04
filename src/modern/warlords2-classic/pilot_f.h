#ifndef WARLORDS2_CLASSIC_PILOT_F_H
#define WARLORDS2_CLASSIC_PILOT_F_H
#include <stdint.h>
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout. */
int16_t w2c_orderTargetTile(int16_t record, int16_t *x, int16_t *y, const uint8_t *records, const uint8_t *sites,
                            const uint8_t *armies);
int16_t w2c_randomNearbyTileIs457(W2cRandom *random, int16_t dx, int16_t dy, int16_t *out, const uint8_t *offsets,
                                  const uint8_t *workspace);
void w2c_linkRandomMapNodes(W2cRandom *random, uint8_t *workspace);
#endif
