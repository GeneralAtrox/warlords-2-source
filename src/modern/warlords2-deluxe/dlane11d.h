#ifndef WARLORDS2_DELUXE_DLANE11D_H
#define WARLORDS2_DELUXE_DLANE11D_H
#include <stdint.h>

/* Lane 11 group d: block-form adapters for dos_check (Deluxe 2.2.4). Each takes the original's arguments and the
   memory blocks it reads, builds the saved-city session over them and calls the live function.
   state is the game-state segment from offset 0 (at least 0x1800 bytes: side word 0x110, army count 0x181,
   capitals 0x193 + 20 * side, turn word 0x135, ruin records 0x811 (31 bytes), item records 0xce9 (29 bytes),
   terrain classes 0x710, city count 0x157b and 65-byte city records from 0x157d); tiles is the tile segment
   (112 x 156 words, then the 22-byte army records from 0x8880). */

int16_t w2d_chooseComputerHeroObjectiveBlocks(int16_t slot, uint8_t *heroes, const uint8_t *plan, uint8_t *seed,
                                              uint8_t *message);
int w2d_isComputerHeroSiteEligibleBlocks(uint8_t *state, uint8_t *tiles, const uint8_t *roads,
                                         const uint8_t *plan, int16_t site, int16_t hero);
void w2d_claimUnassignedCityRegionBlocks(uint8_t *state, uint8_t *tiles);
void w2d_collectDroppedHeroItemsBlocks(uint8_t *state, uint8_t *tiles, const uint8_t *selected,
                                       uint16_t army_segment, int16_t x, int16_t y);
#endif
