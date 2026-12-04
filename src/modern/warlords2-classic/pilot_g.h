#ifndef WARLORDS2_CLASSIC_PILOT_G_H
#define WARLORDS2_CLASSIC_PILOT_G_H
#include <stdint.h>
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout. The random-map workspace is the
   block the far pointer at 451b:002a (DGROUP 0x3f8a) points at. */
void w2c_wanderMapPoint(W2cRandom *r, int16_t *x, int16_t *y, int16_t faces, int16_t snapToEdge);
void w2c_resetMapWorkspaceTiles(uint8_t *workspace, uint8_t *flags);
int16_t w2c_mapWorkspaceShoreTile(int16_t x, int16_t y, const uint8_t *workspace);
void w2c_nameWorkspaceCity(W2cRandom *r, const uint8_t *workspace, const uint8_t *options, uint8_t *cities,
                           int16_t city);
#endif
