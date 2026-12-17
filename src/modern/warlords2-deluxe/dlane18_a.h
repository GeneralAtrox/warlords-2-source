#ifndef WARLORDS2_DELUXE_DLANE18_A_H
#define WARLORDS2_DELUXE_DLANE18_A_H

#include <stdint.h>

#include "dlane18_a_calls.h"

/* Lane 18 group a (research/check-specs-deluxe-lane18a.tsv): the new hero dialog of Deluxe 2.2.4 (overlay segment
   89e7, W3 0.10b War3/Newhero.cpp), the item hand-over helpers of the item dialog and the fight order dialog's draw
   handler. Each routine takes the original's globals as blocks in the original byte layout; the original callees
   are bound through dlane18_a_calls.c. */

static __inline int16_t l18a_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l18a_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* dlane18_a_newhero.c. shown is the sex byte of the offered hero (ds:0x85b3), answered its answered byte (ds:0x85b2),
   city its city word (ds:0x85cd), price the price word (ds:0x1ce6), strings the text file handle (ds:0x00af), game
   the segment 3ba8, frame the far address of the four 50-byte text buffers the texts are written in (the lowest
   first; the original's bp-0xe6), event the 9-word dialog event, ally_flags byte 4 of the 29 six-byte unit records
   (ds:0x8164). */
void w2d_setNewheroSex(int16_t sex, uint8_t *shown, const int16_t *city, const int16_t *price, const int16_t *strings,
                       const uint8_t *game, uint32_t frame);
int16_t w2d_chooseClassTwoAllyType(const uint8_t *ally_flags);
void w2d_newheroLegal(const uint8_t *shown);
int16_t w2d_newheroEvent(const uint8_t *event, const uint8_t *answered);
void w2d_newheroCursor(void);
void w2d_newheroPrePost(int16_t phase);
void w2d_newheroDraw(void);
void w2d_ftorderDraw(void);

/* dlane18_a_items.c. state is the segment 3ba8 (the 22 map items are 29-byte records with their state at 0xcff),
   armies the army records (2dc1:8880, 22 bytes each, the count at 3ba8:0181), roads the road bytes (segment 297d,
   112 a row), tiles the map squares (segment 2dc1, two bytes each). army and at start with the square's x and y. */
void w2d_giveItemToArmyBlocks(const uint8_t *army, int16_t item, uint8_t *state, const uint8_t *armies, uint8_t *roads);
void w2d_dropItemAtBlocks(const uint8_t *at, int16_t item, uint8_t *state, const uint8_t *tiles);

#endif
