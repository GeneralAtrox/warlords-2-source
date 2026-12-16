#ifndef WARLORDS2_CLASSIC_PILOT_E_H
#define WARLORDS2_CLASSIC_PILOT_E_H

#include <stdint.h>

uint16_t w2c_mapNeighbourTerrainBlockedMask(const uint8_t *workspace, int16_t x, int16_t y);
void w2c_collectCityTopLeftTiles(uint8_t *workspace, uint8_t *city_block);
void w2c_cityApplyPillageBlock(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city);
void w2c_cityApplySackBlock(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city);

#endif
