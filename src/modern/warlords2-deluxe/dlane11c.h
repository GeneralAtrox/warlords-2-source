#ifndef WARLORDS2_DELUXE_DLANE11C_H
#define WARLORDS2_DELUXE_DLANE11C_H
#include <stdint.h>

#include "saved_player.h"

/* Lane 11 group C: block forms of the Deluxe 2.2.4 computer assault and standing-order functions. state is the
   game-state segment (3ba8: side word 0x110, city count word 0x157b, 65-byte city records from 0x157d), plan the
   side's computer plan (far pointer ds:0xb22, 1,068 bytes), attributes the 29 six-byte unit records (ds:0x8160),
   routes the city route table (far pointer ds:0x7d2e), seed the Borland generator state (4 bytes). */

/* The session the live functions read, built over the original's blocks (dlane11c_session.c). */
W2DSavedCitySession *w2d_l11c_open(uint8_t *state, const uint8_t *plan);
/* Adds the city route table and the generator state. */
void w2d_l11c_routes(const uint8_t *routes, const uint8_t *seed);
/* Copies the side's plan and the generator state back to the original's blocks. */
void w2d_l11c_close(uint8_t *plan, uint8_t *seed);
W2DSavedPlayer *w2d_l11c_player(void);

void w2d_assignAssaultProductionBlocks(uint8_t *state, uint8_t *plan, const uint8_t *attributes);
void w2d_restoreAssaultRallyBlocks(uint8_t *state, uint8_t *plan);
int16_t w2d_rankAssaultRivalsBlocks(uint8_t *state, uint8_t *plan, const uint8_t *routes, uint8_t *seed);
void w2d_considerNewAssaultBlocks(uint8_t *state, uint8_t *plan, const uint8_t *routes, const uint8_t *attributes,
                                  uint8_t *seed);
#endif
