#ifndef WARLORDS2_DELUXE_DLANE12_C_H
#define WARLORDS2_DELUXE_DLANE12_C_H
#include <stdint.h>

#include "saved_player.h"

/* Lane 12 group c: block forms of the Deluxe 2.2.4 computer neutral-city and production functions. state is the
   game-state segment (3ba8: side word 0x110, hidden-map word 0x124, army count word 0x181, city count word 0x157b,
   65-byte city records from 0x157d), armies the 22-byte army records of the tile segment (2dc1:0x8880), roads the
   road/visibility map (112 by 156 bytes), plan the side's computer plan (far pointer ds:0xb22, 1,068 bytes) and
   attributes the 29 six-byte unit records (ds:0x8160). */

/* The session the live functions read, built over the original's blocks (dlane12_c_session.c). cities says whether
   state holds the city table. */
W2DSavedCitySession *w2d_l12_c_open(uint8_t *state, const uint8_t *plan, const uint8_t *attributes, int cities);
/* Copies the side's plan back to the original's block. */
void w2d_l12_c_close(uint8_t *plan);

int16_t w2d_nearestPlayerArmyDistanceBlocks(uint8_t *state, uint8_t *armies, const uint8_t *roads, int16_t x,
                                            int16_t y, int16_t owner);
void w2d_rateComputerProductionBlocks(uint8_t *state, uint8_t *plan, const uint8_t *attributes);
#endif
