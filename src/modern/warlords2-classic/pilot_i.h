#ifndef WARLORDS2_CLASSIC_PILOT_I_H
#define WARLORDS2_CLASSIC_PILOT_I_H
#include <stdint.h>
#include "random.h"

/* Globals are passed as pointers to blocks with the original byte layout. */
int16_t w2c_terrainNear(int16_t x, int16_t y, int16_t type, const uint8_t *workspace);
void w2c_unlockMapWorkspace(void);
void w2c_noopPlaceStackHook(void);
void w2c_rollSideNameSlots(W2cRandom *r, uint8_t *names, const uint8_t *workspace);
void w2c_randomAddProduction(W2cRandom *r, const uint8_t *magicTable, const uint8_t *armyTable,
                             const uint8_t *cityCount, uint8_t *cities);
#endif
