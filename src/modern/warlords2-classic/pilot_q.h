#ifndef WARLORDS2_CLASSIC_PILOT_Q_H
#define WARLORDS2_CLASSIC_PILOT_Q_H
#include <stdint.h>
#include "random.h"

/* Round 3, agent q. Globals are passed as pointers to blocks with the original byte layout. */
void w2c_sortStackArmyListByRank(int16_t count, int16_t preferMarked, uint8_t *state, const uint8_t *twoMarked,
                                 const uint8_t *armies, const uint8_t *typeTable);
int16_t w2c_mapBlockedMaskTileKindListed(int16_t x, int16_t y, const uint8_t *workspace);
int16_t w2c_collectStackAtTile(int16_t x, int16_t y, uint8_t *out, int16_t minMoves, const uint8_t *side,
                               const uint8_t *armyCount, const uint8_t *armies, uint8_t *state, uint8_t *twoMarked);
int16_t w2c_collectStackAtTileByOrder(int16_t x, int16_t y, uint8_t *out, int16_t orderHigh, int16_t orderLow,
                                      int16_t minMoves, const uint8_t *side, const uint8_t *armyCount,
                                      const uint8_t *armies, uint8_t *state, uint8_t *twoMarked);
void w2c_randomMapSettleTerrainFlags(W2cRandom *random, uint8_t *workspace, uint8_t *flags, uint8_t *map,
                                     const uint8_t *classes);
#endif
