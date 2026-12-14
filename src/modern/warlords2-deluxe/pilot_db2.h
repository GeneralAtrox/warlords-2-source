#ifndef WARLORDS2_DELUXE_PILOT_DB2_H
#define WARLORDS2_DELUXE_PILOT_DB2_H
#include <stdint.h>

/* More block-form versions for tools/check_function.py (agent db): the functions that read a saved-city
   session, reached here from the original's globals. See pilot_db.h. */

int16_t w2d_rankAssaultTargetsBlocks(const uint8_t *cities, uint8_t *plan, uint8_t *distance, int16_t fallback,
                                     int16_t rival, uint8_t *out_cities, uint8_t *out_costs);
void w2d_rollAssaultPolicyBlocks(uint8_t *plan, int16_t slot, const uint8_t *side, const uint8_t *modes,
                                 const uint8_t *humans, const uint8_t *gold, uint32_t *seed);
int16_t w2d_findNearbyNeutralCitiesBlocks(const uint8_t *cities, const uint8_t *tiles, const uint8_t *classes,
                                          const uint8_t *routes, const uint8_t *plan, int16_t origin,
                                          uint8_t *nearby, uint8_t *distances);
int w2d_isComputerHeroItemEligibleBlocks(const uint8_t *items, const uint8_t *roads, const uint8_t *tiles,
                                         const uint8_t *classes, const uint8_t *cities, const uint8_t *side,
                                         int16_t item);
int16_t w2d_razeCityMapBlocks(uint8_t *cities, uint8_t *tiles, int16_t x, int16_t y);
int16_t w2d_chooseHeroAllyTypeBlocks(const uint8_t *attributes, int8_t selector, uint32_t *seed);

#endif
