#ifndef WARLORDS2_CLASSIC_PILOT_Z2_H
#define WARLORDS2_CLASSIC_PILOT_Z2_H
#include <stdint.h>

/* Block forms (agent z, list 2). Globals are blocks with the original byte layout: current side word 3c04:0x110,
   army count word 3c04:0x181, side records 3c04:0x185 (0x14 bytes), city block 3c04:0x157b, armies 2e1d:0x8880
   (0x16 bytes), map 2e1d:0 (0xe0 bytes per row), flag map 29d9:0 (0x70 per row), income words ds:0x5dca, city
   counts ds:0x5dea, upkeep words ds:0x5dda, army list ds:0x5e1e, position words ds:0x3250 and 0x3252. */
void w2c_recalcIncomeBlock(const uint8_t *cities, uint8_t *income, const uint8_t *counts, const uint8_t *armyCount,
                           uint8_t *armies, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items, uint8_t *names);
void w2c_applyIncomeBlock(int16_t edition, const uint8_t *side, uint8_t *sides, uint8_t *income, uint8_t *upkeep,
                          const uint8_t *cities, const uint8_t *counts, const uint8_t *armyCount, uint8_t *armies,
                          uint8_t *itemCount, uint8_t *itemIds, uint8_t *items, uint8_t *names);
int16_t w2c_deliveryDestinationAtBlock(int16_t x, int16_t y, const uint8_t *side, const uint8_t *cities,
                                       const uint8_t *items, const uint8_t *fogMap, const uint8_t *hiddenMap);
void w2c_resetMovementBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies, uint8_t *list,
                            uint8_t *itemCount, uint8_t *itemIds, uint8_t *items, uint8_t *names,
                            const uint8_t *typeTable);
void w2c_disembarkCityArmiesBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                  const uint8_t *cities);
int16_t w2c_resetArmyOrderFlagsBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                     const uint8_t *sides, uint8_t *pos);
uint32_t w2c_findNextAvailableArmyBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies, uint8_t *pos,
                                        uint16_t armySegment);
void w2c_fortifyStationaryArmiesBlock(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies,
                                      uint8_t *map, const uint8_t *flagMap, const uint8_t *classes);
void w2c_setCityTilesBlock(const uint8_t *city, int16_t tile, uint8_t *map);
#endif
