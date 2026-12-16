#ifndef WARLORDS2_CLASSIC_LANE6_CITY_DRAW_H
#define WARLORDS2_CLASSIC_LANE6_CITY_DRAW_H

#include <stdint.h>

/* The city dialog's draw (7204:06de, WARLORD2.EXE 1.02) in block form; state as in lane6_city.h.
 * layout is ds:0xe9e: the chosen army type, then the places of the dialog's texts, pictures and armies.
 * scenario is 3c04:0 (sites at 0x811, cities at 0x157d), tiles 2e1d:0 (the map), armies 2e1d:0x8880.
 * work holds the dialog's texts: two lines of 50 bytes, then the picture's three lines of 40. */

/* 7204:06de: Draws the city dialog's panel for its mode: information, buying, production, vectoring or a site. */
void w2c_drawCityDialog(int16_t whole, const uint8_t *menu_locked, const uint8_t *state, const uint8_t *layout,
    const uint8_t *scenario, const uint8_t *tiles, const uint8_t *armies, uint8_t *work);

#endif
