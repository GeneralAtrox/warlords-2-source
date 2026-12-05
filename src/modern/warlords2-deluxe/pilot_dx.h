#ifndef WARLORDS2_DELUXE_PILOT_DX_H
#define WARLORDS2_DELUXE_PILOT_DX_H
#include <stdint.h>

/* Block-form versions of Deluxe functions for tools/check_function.py (Deluxe editions: tools/check_editions.py).
   Each takes the original's own arguments and its globals as pointers to blocks with the original byte layout,
   and calls the rebuilt turn-model function, which stays the behaviour reference. */

int16_t w2d_countCityProductionBlocks(const uint8_t *cities, int16_t city);
int16_t w2d_getRuinAtBlocks(const uint8_t *ruins, int16_t x, int16_t y);

#endif
