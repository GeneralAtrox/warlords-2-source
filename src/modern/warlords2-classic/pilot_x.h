#ifndef WARLORDS2_CLASSIC_PILOT_X_H
#define WARLORDS2_CLASSIC_PILOT_X_H
#include <stdint.h>

#include "block_hooks.h"

/* Round 5, movement group: block forms of the turn-model rebuilds. Globals are passed as pointers to blocks
   with the original byte layout; memory handles and original callees follow block_hooks.h. */
int16_t w2c_gameTurnBlock(const uint8_t *turn);
#endif
