#include "block_hooks.h"

/* Original-callee hooks shared by the block-form rebuilds in pilot_z*.c; the callers declare them with
   W2C_CALLEE. 828e:04fa (nearest_city): the city nearest (x, y) owned by `owner` (14 = any), or -1; with
   visibleOnly it skips cities hidden by the fog. 7087:14ac (armytype_lookup): copies the 0x3e-byte army type
   record whose first word is `type` to `dest`. */
W2C_CALLEE_HOOK(int16_t, w2c_nearestCityBlocks, (int16_t x, int16_t y, int16_t owner, int16_t visibleOnly))
W2C_CALLEE_HOOK(void, w2c_armytypeLookupBlocks, (int16_t type, uint8_t *dest))
