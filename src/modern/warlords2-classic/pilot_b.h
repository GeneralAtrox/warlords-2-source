#ifndef WARLORDS2_CLASSIC_PILOT_B_H
#define WARLORDS2_CLASSIC_PILOT_B_H
#include <stdint.h>
#include "random.h"

/* Original global blocks are passed as pointers to bytes with the DOS layout. */
uint16_t w2c_mapEdgeSide(int16_t x, int16_t y);
void w2c_clampMapPoint(int16_t *x, int16_t *y);
int16_t w2c_siteRankBeforeSite(int16_t site, const uint8_t *site_count, const uint8_t *records);
void w2c_armyTileTotals(int16_t x, int16_t y, int16_t *count, int16_t *strength, int16_t *heavies,
                        const uint8_t *army_count, const uint8_t *armies);
void w2c_sortArmiesByType(int16_t *list, const uint8_t *armies);
int16_t w2c_randomCityValue(W2cRandom *random, const uint8_t *cities, const uint8_t *options, int16_t city);
void w2c_placeMapTileBlock(const int16_t *point, int16_t type, uint8_t *map);
int16_t w2c_siteAtTileUnlessFlagged(int16_t x, int16_t y, int16_t *site_type, const uint8_t *terrain_types,
                                    const uint8_t *map, const uint8_t *site_count, const uint8_t *site_records);
#endif
