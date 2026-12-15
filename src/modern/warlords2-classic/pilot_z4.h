#ifndef WARLORDS2_CLASSIC_PILOT_Z4_H
#define WARLORDS2_CLASSIC_PILOT_Z4_H
#include <stdint.h>

#include "block_hooks.h"

/* Block forms of the computer player's city bookkeeping. Globals are blocks with the original byte layout:
   cities = 3c04:0x157b (count word, 0x41-byte records from +2: x +0, y +2, owner +0x15, production slots
   +0x16..+0x1a), ai = the block the far pointer at ds:0x40ee points to (per-city plan state at +0x56, hidden
   and flying flags at +0x11e), seen = the map flag bytes at 29d9:0 (112 per row), terrain = 2e1d:0 (one word
   per tile, 0xe0 per row), classes = the terrain class table 3c04:0x710, unitTable = ds:0x45c4 (6 bytes per
   unit type). scratch is six spare bytes that the neighbour call fills and that are put back afterwards. */
void w2c_checkCitySeenBlock(int16_t city, const uint8_t *cities, const uint8_t *seen, uint8_t *ai);
void w2c_clearSeenCityFlagsBlock(const uint8_t *enabled, const uint8_t *cities, const uint8_t *seen, uint8_t *ai);
void w2c_markFlyingCitiesBlock(const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                               const uint8_t *unitTable, uint8_t *ai);
void w2c_reviewHiddenProductionBlock(const uint8_t *side, const uint8_t *cities, uint8_t *ai, uint8_t *scratch,
                                     const uint8_t *terrain, const uint8_t *classes, const uint8_t *links);
void w2c_updateHiddenCityPlansBlock(const uint8_t *enabled, const uint8_t *cities, const uint8_t *seen, uint8_t *ai,
                                    uint8_t *scratch, const uint8_t *terrain, const uint8_t *classes,
                                    const uint8_t *links);
void w2c_evaluateComputerCitiesBlock(int16_t side, const uint8_t *enabled, const uint8_t *cities,
                                     const uint8_t *terrain, const uint8_t *classes, const uint8_t *unitTable,
                                     const uint8_t *seen, uint8_t *ai, const uint8_t *links);
void w2c_prepareComputerCitiesBlock(const uint8_t *side, const uint8_t *enabled, const uint8_t *enabled2,
                                    const uint8_t *cities, uint8_t *ai, uint8_t *turnTable);
void w2c_vectorPlanProductionBlock(const uint8_t *side, const uint8_t *cities, uint8_t *ai);
#endif
