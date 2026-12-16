#ifndef WARLORDS2_CLASSIC_STRATEGIC_COLORS_H
#define WARLORDS2_CLASSIC_STRATEGIC_COLORS_H

#include <stdint.h>

/* The strategic map's picture and its colours (834b, WARLORD2.EXE 1.02). */

/* 834b:2785: Draws one square of the strategic map's picture again, two by two points; water's are at random. load is
 * set when the colours are not in memory. */
void w2c_updateStrategicMapTilePixels(int16_t load, int16_t x, int16_t y, uint8_t *picture, const uint8_t *map,
    const uint8_t *seen, uint8_t **palette, uint8_t **colors, uint8_t **fog_bottom_right,
    uint8_t **fog_bottom_left, uint8_t **fog_top_right, uint8_t **fog_top_left, uint8_t **bottom_right,
    uint8_t **bottom_left, uint8_t **top_right, uint8_t **top_left);
/* 834b:2bb6: Frees the strategic map's eleven tables of colours. */
void w2c_freeStrategicMapColors(const uint8_t *tables);

#endif
