#ifndef WARLORDS2_CLASSIC_PILOT_J_H
#define WARLORDS2_CLASSIC_PILOT_J_H
#include <stdint.h>

/* Random-map workspace helpers (the block the far pointer at 451b:002a points at) and two empty functions.
   Each takes the workspace itself, as in tools/check_function.py. */
uint16_t w2c_mapNeighbourBlockedMask(int16_t x, int16_t y, const uint8_t *workspace);
void w2c_mapWorkspaceSetLandTarget(uint8_t *workspace);
void w2c_mapWorkspaceOrderCornerPairs(uint8_t *workspace);
void w2c_doNothingA(void);
void w2c_doNothingB(void);
#endif
