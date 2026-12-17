#ifndef W2D_DLANE3_CLICK_H
#define W2D_DLANE3_CLICK_H

#include <stdint.h>

/* A click on the map view (643e, W2.EXE 2.2.4). */

/* 643e:0034: A click on a square: the left button does what clickKind says (move, select, look at the city or
 * site), any other tells about the square in a popup while it is explored. work is 100 bytes for texts, left 0. */
void w2d_clickTacticalSquare(int16_t x, int16_t y, const uint8_t *event, uint8_t shown, uint8_t *popup,
    const uint8_t *state, const uint8_t *tiles, const uint8_t *roads, const uint8_t *list, const uint8_t *armies,
    const uint8_t *view, const uint8_t *side, const uint8_t *files, uint8_t *work);

#endif
