#ifndef WARLORDS2_DELUXE_DLANE13_PRODUCTION_H
#define WARLORDS2_DELUXE_DLANE13_PRODUCTION_H

#include "dlane13_victory.h"
#include "production.h"

/* dlane13_production.c: panel is ds:0xf16 (city, x, y, selected type words). */
void w2d_chooseCityProductionBlocks(int16_t slot, uint8_t *state, uint8_t *panel);
void w2d_applyCityProductionBlocks(uint8_t *state, uint8_t *panel);
void w2d_stopCityProductionBlocks(uint8_t *state, uint8_t *panel);
uint32_t w2d_recruitCityArmyBlocks(int16_t city, int16_t x, int16_t y, int16_t destination, uint8_t *state,
                                   const uint8_t *armies, uint8_t *scratch, uint32_t scratch_far);

#endif
