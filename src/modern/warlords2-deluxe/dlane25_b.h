#ifndef WARLORDS2_DELUXE_DLANE25_B_H
#define WARLORDS2_DELUXE_DLANE25_B_H

#include <stdint.h>

#include "dlane25_b_calls.h"

/* Lane 25 group b (research/check-specs-deluxe-lane25b.tsv): the overview map's view box of Deluxe 2.2.4, segment
   b980. Each routine takes the original's globals as blocks in the original byte layout; the original callees are
   bound through dlane25_b_calls.c. game is the game-state segment 3ba8 (computer levels 0xd0, sides alive 0x137,
   side order 0x163, view 0x175 top, 0x177 left, 0x179 bottom, 0x17b right, focus x/y 0x17d/0x17f, 20-byte side
   records from 0x189 with the home square x/y first). box is ds:0x9c08 (left, top, width, height of the box in map
   squares), placed ds:0x2fae, shown ds:0x2faf, ready ds:0x2fb0. */

enum { L25B_BOX_LEFT = 0, L25B_BOX_TOP = 1, L25B_BOX_WIDTH = 2, L25B_BOX_HEIGHT = 3 };

static __inline int16_t l25b_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l25b_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

void w2d_initOverviewBox(const uint8_t *game, int16_t *box, uint8_t *placed, uint8_t *ready);
void w2d_resetOverviewBox(uint8_t *placed, uint8_t *ready);
void w2d_centreOverviewMap(int16_t x, int16_t y, uint8_t *game, int16_t *box, const uint8_t *shown,
    const uint8_t *ready);
void w2d_eraseShownOverviewBox(const int16_t *box, const uint8_t *shown, const uint8_t *ready);
void w2d_showOverviewBox(const uint8_t *graphics, const int16_t *box, uint8_t *shown, const uint8_t *ready);
void w2d_clearOverviewBoxShown(uint8_t *shown);
void w2d_eraseOverviewBox(int16_t x, int16_t y, const int16_t *dialogs, const uint8_t *screen);
void w2d_drawOverviewBox(int16_t x, int16_t y, const int16_t *dialogs, const uint8_t *screen);

#endif
