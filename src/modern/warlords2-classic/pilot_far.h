#ifndef WARLORDS2_CLASSIC_PILOT_FAR_H
#define WARLORDS2_CLASSIC_PILOT_FAR_H
#include <stdint.h>

/* Functions that reach data through a far pointer held in a global. They take the data the pointer
   points at (or, to read or move the pointer itself, a pointer to it), as in tools/check_function.py. */
int16_t w2c_mapWorkspaceCountReached(const uint8_t *workspace);
int16_t w2c_mapWorkspaceTileIs457(int16_t x, int16_t y, const uint8_t *const *workspace);
#endif
