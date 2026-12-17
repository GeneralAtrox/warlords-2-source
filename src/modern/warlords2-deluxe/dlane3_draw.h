#ifndef W2D_DLANE3_DRAW_H
#define W2D_DLANE3_DRAW_H

#include <stdint.h>

/* What the city dialog shows (77f6, W2.EXE 2.2.4). dialog and files as in dlane3_city.h; loaded, block and made as in
 * dlane3_citytext.h; opened is ds:0x37e2, more than 0 while a dialog is open. work is 320 bytes for texts, left 0. */

/* 77f6:02f6: Draws the city dialog in its mode, opening it first when first is set and no dialog is open: the city
 * with its armies or its ground, its history, its production, its vectoring, or a site. */
void w2d_drawCityDialog(uint8_t first, const uint8_t *dialog, const uint8_t *opened, const uint8_t *state,
    const uint8_t *tiles, const uint8_t *armies, const uint8_t *side, const uint8_t *files,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *loaded, uint8_t **texts, uint8_t *made,
    uint8_t *work);

#endif
