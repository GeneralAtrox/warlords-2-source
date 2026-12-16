#ifndef WARLORDS2_CLASSIC_STRATEGIC_VECTORS_H
#define WARLORDS2_CLASSIC_STRATEGIC_VECTORS_H

#include <stdint.h>

/* The strategic map of a side's production (834b, WARLORD2.EXE 1.02): which cities send their armies where. whole and
 * marks are as in strategic_layers.h; work is the cities that are drawn already. */

/* 834b:08df: One city's vectors: where its armies go and whose come to it. needed is -1 or the number of cities that
 * want to join in: cities that already get too many are left out. */
void w2c_drawSingleCityVectorMap(const uint8_t *area, int16_t city, int16_t needed, const uint8_t *whole,
    const uint8_t *marks, const uint8_t *scenario, uint8_t *work);
/* 834b:1817: All of the side's vectors at once, a frame round the chosen city. */
void w2c_drawAllCitiesVectorMap(const uint8_t *area, int16_t chosen, const uint8_t *whole, const uint8_t *marks,
    const uint8_t *scenario, uint8_t *work);

#endif
