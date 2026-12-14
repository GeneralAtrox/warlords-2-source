#ifndef WARLORDS2_DELUXE_PILOT_DA3_H
#define WARLORDS2_DELUXE_PILOT_DA3_H
#include <stdint.h>

/* Block-form versions of the Deluxe 2.2.6 computer assault planning functions for tools/check_function.py (see
   pilot_da.h). state is the game-state segment (4a4b: side byte 0x110, city count word 0x157b, 65-byte city
   records from 0x157d with the owner at +0x15), plan the computer plan the far pointer ds:0xbac points at, routes
   the 1,200-byte city route table (six neighbour bytes a city, then their costs from +600) that the far pointer
   ds:0x7dbe points at. */

int16_t w2d_rankRecruitmentCityBlocks(const uint8_t *state, const uint8_t *plan, uint8_t *seed, int16_t fallback);
void w2d_measureAssaultRoutesBlocks(const uint8_t *state, uint8_t *scratch, const uint8_t *routes, int16_t start);
void w2d_countRivalNeighborsBlocks(const uint8_t *state, uint8_t *plan, const uint8_t *routes, int16_t slot);
int16_t w2d_refreshAssaultTargetsBlocks(const uint8_t *state, uint8_t *plan, const uint8_t *routes, int16_t slot);
#endif
