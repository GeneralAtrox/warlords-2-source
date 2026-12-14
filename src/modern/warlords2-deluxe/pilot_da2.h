#ifndef WARLORDS2_DELUXE_PILOT_DA2_H
#define WARLORDS2_DELUXE_PILOT_DA2_H
#include <stdint.h>

/* Block-form versions of Deluxe 2.2.6 movement and map display functions for tools/check_function.py (see
   pilot_da.h). */

int16_t w2d_setShortDistBlocks(const uint8_t *move, uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                               const uint8_t *costs);
void w2d_resetCityBlocks(uint8_t *frame, const uint8_t *cities, const uint8_t *cost, int16_t city, int16_t setup);
int16_t w2d_checkThisStoreBlocks(uint8_t *frame, const uint8_t *move, uint8_t *path, int16_t slot);
int16_t w2d_lockMapSystemBlocks(uint8_t *frame, const uint8_t *ready);
void w2d_trySweep1Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move);
void w2d_trySweep4Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move);
void w2d_updateFogTilesBlocks(int16_t x, int16_t y, const uint8_t *state, const uint8_t *roads,
                              const uint8_t *flag_a, const uint8_t *flag_b, uint8_t *counter);
void w2d_initializeMapSquaresBlocks(uint8_t *display, const uint8_t *state, const uint8_t *tiles);
void w2d_constructItemDisplayDataBlocks(uint8_t *display, const uint8_t *state, const uint8_t *roads);
#endif
