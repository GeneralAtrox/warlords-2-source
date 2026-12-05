#ifndef WARLORDS2_CLASSIC_PILOT_P_H
#define WARLORDS2_CLASSIC_PILOT_P_H
#include <stdint.h>

#include "block_hooks.h"
#include "path_cache.h"

/* Globals are passed as pointers to blocks with the original byte layout; original callees follow
   block_hooks.h. */

/* 1.02 24d0:0002 and 24d0:0065: the drawing context's colour swap and pixel plot. Their rebuild is not made
   yet, so the callers reach the original. w2c_lordsDistance (2012:1199) has its own rebuild in path_cache.c. */
W2C_CALLEE(int16_t, w2c_setDrawColour, (int16_t colour));
W2C_CALLEE(void, w2c_plotDrawPixel, (int16_t x, int16_t y));

int16_t w2c_mapDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void w2c_drawMiniMapCell(int16_t x, int16_t y, const uint8_t *miniMapOn, const uint8_t *terrain,
                         const uint8_t *colours);
#endif
