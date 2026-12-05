#ifndef WARLORDS2_DELUXE_PILOT_DM_H
#define WARLORDS2_DELUXE_PILOT_DM_H
#include <stdint.h>

/* Block-form versions of Deluxe movement functions whose originals reach the pathfinder's frame through the
   EMS memory manager (tools/check_deluxe.py). frame is the block behind the handle the original locks: the
   W2DMovementFrame byte layout (terrain 112 x 156, then 20 route slots of 214 bytes). */

int16_t w2d_terrainInfoBlocks(const uint8_t *frame, int16_t x, int16_t y, int16_t *sea, int16_t *land);
uint8_t w2d_terrainCostBlocks(const uint8_t *frame, const uint8_t *move, int16_t x, int16_t y, int16_t bonus,
                              int16_t *stop);
void w2d_clearStoreBlocks(uint8_t *frame, int16_t slot);
void w2d_clearStorePathsBlocks(uint8_t *frame, const uint8_t *ready);
int16_t w2d_onStorePathBlocks(const uint8_t *frame, int16_t x, int16_t y, int16_t slot);

#endif
