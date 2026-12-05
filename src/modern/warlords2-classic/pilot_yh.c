#include "pilot_y.h"

/* Original-callee hooks defined by agent y (see block_hooks.h). Each is the block-form entry of a function
   that has no block-form rebuild yet. */
W2C_CALLEE_HOOK(int16_t, w2c_armiesAtTileBlocksy, (int16_t x, int16_t y, int16_t *count))
W2C_CALLEE_HOOK(void, w2c_scrollMapDisplayBlocksy, (int16_t direction))
W2C_CALLEE_HOOK(void, w2c_selectPlanSuppliersBlocksy, (int16_t plan))
W2C_CALLEE_HOOK(void, w2c_hiddenMapUpdateBlocksy, (void))
W2C_CALLEE_HOOK(int16_t, w2c_planCityCheckBlocksy, (int16_t city))
W2C_CALLEE_HOOK(void, w2c_armytypeLookupBlocksy, (int16_t type, uint8_t *dest))
