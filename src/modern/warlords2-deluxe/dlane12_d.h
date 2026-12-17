#ifndef WARLORDS2_DELUXE_DLANE12_D_H
#define WARLORDS2_DELUXE_DLANE12_D_H
/* Lane 12 group d: block-form adapters that call live Deluxe functions with the DOS 2.2.4 memory blocks. */
#include <stdint.h>
#include "block_hooks.h"

W2D_CALLEE(void, w2d_l12_dDrawSquare, (int16_t x, int16_t y, int16_t flag));

void w2d_syncSelectedArmyGroupBlocks(const uint8_t *group, uint8_t *armies, uint8_t *work);
int16_t w2d_findNearestCityInRegionBlocks(uint8_t *state, uint8_t *tiles, int16_t x, int16_t y, int16_t region);
void w2d_installNewArmyBlocks(int16_t index, const uint8_t *record, uint8_t *state, uint8_t *map,
                              const uint8_t *view, const uint8_t *windows);
void w2d_buildArmyMovementAttributesBlocks(const uint8_t *records, uint8_t *attributes);
void w2d_setupScenarioCitiesBlocks(uint8_t *state, uint8_t *tiles, const uint8_t *records, uint32_t *seed);
#endif
