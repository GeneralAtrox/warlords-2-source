#ifndef WARLORDS2_CLASSIC_PILOT_AB6_H
#define WARLORDS2_CLASSIC_PILOT_AB6_H
#include <stdint.h>
#include "block_hooks.h"

/* Block forms of the Classic map-drawing and fog functions in segment 8611 (round 6, batch 6). Globals are pointers
   to blocks with the original byte layout; a handle global is uint8_t ** (block_hooks.h). */

/* 1.02 8611:1055, a second copy of the neighbour mask at 8611:0f6f with its own offset tables (ds:0x2efa, 0x2f0a) and
   a caller value for the neighbours that are off the map. */
int16_t w2c_hiddenNeighbourMaskEdgeBlock(int16_t x, int16_t y, int16_t edge, const uint8_t *flag, const uint8_t *dx,
                                         const uint8_t *dy, const uint8_t *seen);

/* 1.02 8611:175c, with the memory-manager handle of the exploration buffer. */
void w2c_revealWorldWhenCitiesSeenBlock(uint8_t **handle, uint8_t **buffer, uint8_t *hidden, const uint8_t *types,
                                        const uint8_t *active, const uint8_t *cityCount, const uint8_t *cities,
                                        const uint8_t *tiles, const uint8_t *classes, uint8_t *cache);
#endif
