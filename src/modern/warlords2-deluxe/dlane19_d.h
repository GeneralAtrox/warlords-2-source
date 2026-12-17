#ifndef WARLORDS2_DELUXE_DLANE19_D_H
#define WARLORDS2_DELUXE_DLANE19_D_H

#include <stdint.h>

#include "dlane19_d_calls.h"

/* Lane 19 group d (research/check-specs-deluxe-lane19d.tsv): the group movement helpers, the army move preview
   and the conquest dialog handlers of Deluxe 2.2.4 (overlay segments 9789 and 9c78). Each routine takes the
   original's globals as blocks in the original byte layout; the original callees are bound through
   dlane19_d_calls.c. ptrs is an array of far pointers into the army table, selected a flag byte per entry,
   armies the army table (segment 2dc1 from 0x8880, 22-byte records), attrs the unit attribute table
   (ds:0x8160, 6 bytes per type). */

/* dlane19_d_group.c */
uint8_t w2d_groupCanFly(const uint8_t *ptrs, const uint8_t *selected, int16_t count, const uint8_t *attrs,
                        const uint8_t *armies);
void w2d_groupMinMovement(const uint8_t *ptrs, const uint8_t *selected, int16_t count, const uint8_t *armies,
                          uint8_t *minimum);

/* dlane19_d_preview.c */
void w2d_pathPreviewSendEnd(const uint8_t *active, const uint8_t *square);
void w2d_pathPreviewMove(void);

/* dlane19_d_victory.c */
void w2d_victoryCursor(void);
void w2d_victoryPrePost(int16_t phase);
void w2d_victoryDraw(void);

#endif
