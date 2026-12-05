#ifndef WARLORDS2_CLASSIC_PILOT_AB5_H
#define WARLORDS2_CLASSIC_PILOT_AB5_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Round 6, agent ab, batch 5: turn order, side hand-over, map owners and nearest city.
   Globals are passed as pointers to blocks with the original byte layout; original callees follow block_hooks.h. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments. The Ab5 suffix keeps the
   hook names apart from other agents'. */
W2C_CALLEE(int16_t, w2c_cityVisibleAb5, (int16_t mode, int16_t x, int16_t y));        /* 8611:15ff */
W2C_CALLEE(void, w2c_eliminateSidesAb5, (void));                                       /* 8065:18ab */
W2C_CALLEE(void, w2c_endGameCheckAb5, (void));                                         /* 8065:1aed */
W2C_CALLEE(void, w2c_neutralProductionAb5, (void));                                    /* 6bd8:025a */
W2C_CALLEE(void, w2c_writeHistoryAb5, (void));                                         /* 6d51:0d60 */
W2C_CALLEE(void, w2c_drawTurnStripAb5, (int16_t flag));                                /* 8cc6:0952 */

/* 1.02 8065:1732: sets the eight turn-order words (order, 8 words then the index word) to 0..7 and, when the
   random-order option (randomOrder) is set, swaps twenty random pairs; the index restarts at 0. */
void w2c_setTurnOrderBlock(W2cRandom *r, const uint8_t *randomOrder, uint8_t *order);
void w2c_nextSideBlock(W2cRandom *r, const uint8_t *randomOrder, uint8_t *currentSide, uint8_t *newRound,
                       uint8_t *round, const uint8_t *active, uint8_t *order);
void w2c_refreshMapOwnersBlock(const uint8_t *armyCount, const uint8_t *armies, const uint8_t *cityCount,
                               const uint8_t *cities, uint8_t *map);
int16_t w2c_getNearestCityAtBlock(int16_t x, int16_t y, int16_t owner, int16_t visibleOnly,
                                  const uint8_t *hiddenMap, const uint8_t *cityCount, const uint8_t *cities);
#endif
