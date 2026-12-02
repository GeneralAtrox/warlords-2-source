#ifndef WARLORDS2_DELUXE_SCENARIO_WORLD_H
#define WARLORDS2_DELUXE_SCENARIO_WORLD_H
#include "scenario.h"
#include "army.h"
#include <stddef.h>

int16_t w2d_scenarioDice(uint32_t *state, int16_t count, int16_t faces, int16_t adjustment);
int w2d_setupScenarioSites(W2DScenario *s, const uint8_t *item_file, size_t length, uint32_t *seed);
int w2d_beginScenarioWorld(W2DScenario *s, const uint8_t *items, size_t length, uint32_t *seed,
                           W2DArmy armies[1000]);
int w2d_setupScenarioCities(W2DScenario *s, uint32_t *seed);
#endif
