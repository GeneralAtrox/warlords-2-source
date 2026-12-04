#ifndef WARLORDS2_CLASSIC_PILOT_D_H
#define WARLORDS2_CLASSIC_PILOT_D_H
#include <stdint.h>
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout. */
void w2c_assignPlansAtTile(int16_t x, int16_t y, const uint8_t *terrain, const uint8_t *tileTable,
                           uint8_t *plans, const uint8_t *armyCount, const uint8_t *armyPointer,
                           uint16_t armiesSegment);
void w2c_turnDirectionAtRandom(W2cRandom *r, int16_t *direction, const uint8_t *workspace);
void w2c_movePlansToEmptySides(const uint8_t *targets, uint8_t *counts, uint8_t *slots, int16_t type,
                               uint8_t *plans, uint8_t *scenario);
int16_t w2c_sideHasArmyInReachAlt(const uint8_t *armyCount, const uint8_t *currentSide, const uint8_t *armies,
                               const uint8_t *targetX, const uint8_t *targetY);
#endif
