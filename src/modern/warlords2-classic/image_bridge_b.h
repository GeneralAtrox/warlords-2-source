#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_B_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_B_H

#include "image_bridge_g5.h"

/* Comparison library only (W2C_COMPARE): the assault planning state on top of image_bridge_g5.h. No game rule
 * lives here. */

/* w2c_g5Reset, then the side's player record from a block of `bytes` bytes (zero past its end, when the
 * caller's block is shorter than the 1,068-byte record), with `side` as the current side. */
W2cG5 *w2c_bPlayerIn(int side, const uint8_t *ai, unsigned bytes);
/* The side's player record back into the first `bytes` bytes of the block. */
void w2c_bPlayerOut(const W2cG5 *g, int side, uint8_t *ai, unsigned bytes);

/* The route table the far pointer ds:0x4102 points at: words +0 (reached) and +200 (cost) per city, and +400
 * (expanded). Out writes reached and cost for every city and expanded (= reached) for the first `expanded`. */
void w2c_bRoutesIn(W2cAssaultRoutes *routes, const uint8_t *table);
void w2c_bRoutesOut(const W2cAssaultRoutes *routes, uint8_t *table, int expanded);

#endif
