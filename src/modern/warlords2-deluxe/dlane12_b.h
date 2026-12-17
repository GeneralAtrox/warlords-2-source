#ifndef WARLORDS2_DELUXE_DLANE12_B_H
#define WARLORDS2_DELUXE_DLANE12_B_H
#include <stdint.h>

/* Lane 12 group B: block forms of Deluxe 2.2.4 hero item and battle casualty functions. Each takes the original's
   arguments and globals as blocks with the original byte layout and calls the live function. state is the game-state
   segment (2.2.4 3ba8: army count word 0x181, hero slots 0x543, tile classes 0x710, 22 item records of 29 bytes from
   0xce9, loss tables 0x1163); tiles the tile segment (2.2.4 2dc1: two-byte cells, 112 per row, army bank 0x8880);
   count, list and names the item query's scratch (ds:0x87c4, 0x8b92, 0x87d2). army_segment is the tile segment of
   the edition, passed by the spec so the adapters hold no edition constant. */

int16_t w2d_heroItemCommandBlocks(const uint8_t *state, int16_t offset, int16_t segment, uint8_t *count,
                                  uint8_t *list, uint8_t *names, uint16_t army_segment);
void w2d_dropHeroItemsBlocks(uint8_t *state, const uint8_t *tiles, int16_t offset, int16_t segment, int16_t x,
                             int16_t y, uint8_t *count, uint8_t *list, uint8_t *names, uint16_t army_segment);
void w2d_recordBattleCasualtiesBlocks(uint8_t *state, const uint8_t *battle, const uint8_t *attributes,
                                      uint8_t *count, uint8_t *list, uint8_t *names, uint16_t army_segment);
#endif
