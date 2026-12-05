#ifndef WARLORDS2_DELUXE_PILOT_DY_H
#define WARLORDS2_DELUXE_PILOT_DY_H
#include <stdint.h>

/* Block-form versions of Deluxe functions for tools/check_function.py (Deluxe editions: tools/check_editions.py),
   in the style of pilot_dx.h. Each takes the original's own arguments and its globals as pointers to blocks with
   the original byte layout, and calls the rebuilt function, which stays the behaviour reference. */

uint32_t w2d_xorChecksumWordsBlocks(const uint8_t *data, const uint8_t *count, uint8_t *accumulator);
int16_t w2d_findCityProductionSlotBlocks(const uint8_t *cities, int16_t city, int16_t type);
int16_t w2d_cityProductionLevelBlocks(const uint8_t *cities, int16_t city);
int w2d_cityProductionUnderwayBlocks(const uint8_t *cities, int16_t city);
int16_t w2d_getCityAtBlocks(const uint8_t *cities, int16_t x, int16_t y);
void w2d_countCitiesBySideBlocks(const uint8_t *cities, uint8_t *totals);
void w2d_nearestCityCornerBlocks(int16_t army_x, int16_t army_y, int16_t *city_x, int16_t *city_y);
int w2d_standardPlantedAtBlocks(const uint8_t *items, const uint8_t *roads, int side, int16_t *x, int16_t *y);
uint8_t w2d_hiddenNeighborMaskBlocks(const uint8_t *roads, const uint8_t *flag_a, const uint8_t *flag_b,
                                     int16_t x, int16_t y);
int16_t w2d_battleTerrainBlocks(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y);
int16_t w2d_inPortCityBlocks(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y);

#endif
