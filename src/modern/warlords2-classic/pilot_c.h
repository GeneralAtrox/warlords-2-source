#ifndef WARLORDS2_CLASSIC_PILOT_C_H
#define WARLORDS2_CLASSIC_PILOT_C_H

#include <stdint.h>
#include "random.h"
#include "groups.h" /* w2c_armyTypeRecordOffset (1b62:0024) is live */

int w2c_signedTagOrEmpty(const uint8_t *record);
void w2c_setSideTypesFromFlag(const uint8_t *side_present, uint8_t *side_types, int16_t flag);
int w2c_armyIndexFromFarPointer(const uint8_t *army_count, uint16_t offset, uint16_t segment, uint16_t army_segment);
uint32_t w2c_armyAtTileOrClearFlag(const uint8_t *army_count, const uint8_t *armies, uint8_t *map, const uint8_t *tile,
                                   uint16_t army_segment);
int w2c_randomMagicalType(W2cRandom *random, const uint8_t *table);
void w2c_registerCityTilesFromMap(W2cRandom *random, const uint8_t *map, uint8_t *city_count, uint8_t *cities);
int w2c_armyRecordVisibleToSide(int record, const uint8_t *records, const uint8_t *visibility, const uint8_t *map,
                                const uint8_t *terrain_classes, const uint8_t *city_count, const uint8_t *cities,
                                const uint8_t *owner_before_cities, const uint8_t *current_side);

#endif
