#ifndef WARLORDS2_DELUXE_DLANE23_C_H
#define WARLORDS2_DELUXE_DLANE23_C_H

#include <stdint.h>

#include "dlane23_c_calls.h"

/* Lane 23 group c (research/check-specs-deluxe-lane23c.tsv): the map-follow helpers of Deluxe 2.2.4 segment 91a2.
   Each routine takes the original's globals as blocks in the original byte layout; the original callees are bound
   through dlane23_c_calls.c. game is the game-state segment 3ba8 (side to move 0x110, computer levels 0xd0, watch
   flags 0x147, hidden map 0x124, watch computers 0x159, view top/left/bottom/right 0x175..0x17b, centre x/y
   0x17d/0x17f); flags the bytes ds:0x783f and ds:0x7840; option the byte ds:0x00ac; last the shown flag ds:0x8bda
   followed by the last centre y (ds:0x8bdb) and x (ds:0x8bdd); fog the 256-byte fog sprite table ds:0x3235. */

/* 2.2.4 91a2:31d4: whether the map should follow an event at x, y (negative: the centre). */
uint8_t w2d_shouldShowMapSquare(int16_t x, int16_t y, const uint8_t *game, const uint8_t *flags,
    const uint8_t *option, const uint8_t *fog, uint8_t *last);

/* 2.2.4 91a2:33ca: shows the square x, y on the map (redraws or moves it); force by its low byte. */
void w2d_showMapSquare(int16_t x, int16_t y, int16_t force, const int16_t *dialogs, uint8_t *game,
    const uint8_t *flags, const uint8_t *option, uint8_t *last);

/* 2.2.4 91a2:36d8: whether any square of a width x height area at x, y has been seen; options the bytes ds:0x00ad
   and ds:0x00ae, mark the byte ds:0x2f6e, roads the 112 x 156 road segment 297d. */
uint8_t w2d_isAreaSeen(int16_t x, int16_t y, int16_t width, int16_t height, const uint8_t *game,
    const uint8_t *options, const uint8_t *mark, const uint8_t *roads);

#endif
