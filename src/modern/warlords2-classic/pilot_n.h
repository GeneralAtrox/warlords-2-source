#ifndef WARLORDS2_CLASSIC_PILOT_N_H
#define WARLORDS2_CLASSIC_PILOT_N_H
#include <stdint.h>

#include "block_hooks.h"

/* Globals are passed as pointers to blocks with the original byte layout; memory handles and original callees
   follow block_hooks.h. */
void w2c_unlockSideBlock(int16_t side);
void w2c_unlockSharedBlock(void);
void w2c_armytypeUnlock(void);
void w2c_releaseRecordBuffer(void);
void w2c_openRecordBuffer(uint8_t **handle, uint8_t **pointer);

/* Callees without a block-form rebuild yet, reached with the original's arguments. */
W2C_CALLEE(int16_t, w2c_armySlotForPlanBlocks, (int16_t city, int16_t *slot));
W2C_CALLEE(void, w2c_scanThisArmyLocBlocks, (int16_t distance, int16_t x, int16_t y, int16_t status,
                                             int16_t bonus));
W2C_CALLEE(int16_t, w2c_chooseAlternateCityBlocks, (int16_t x, int16_t y, int16_t war));

int16_t w2c_aiCityForType(int16_t type, const uint8_t *side, const uint8_t *cities, uint8_t *ai);
void w2c_rescanLeaderAlternate(const uint8_t *leader, const uint8_t *scan);
#endif
