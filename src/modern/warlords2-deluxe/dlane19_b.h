#ifndef WARLORDS2_DELUXE_DLANE19_B_H
#define WARLORDS2_DELUXE_DLANE19_B_H

#include <stdint.h>

#include "dlane19_b_calls.h"

/* Lane 19 group b (research/check-specs-deluxe-lane19b.tsv): the number drawer of overlay segment a7c3 and the
   'offer of peace' dialog of overlay segment b4af of Deluxe 2.2.4. Each routine takes the original's globals as
   blocks in the original byte layout; the original callees are bound through dlane19_b_calls.c. game is the
   game-state segment 3ba8, locked the byte ds:0x2d5a, event the dialog event (word 0 its type, word 1 its
   message). */

/* dlane19_b_number.c */
void w2d_drawNumberDigits(int16_t x, int16_t y, uint16_t value, int16_t width, int16_t a, int16_t b);
void w2d_drawNumberChar(void);
void w2d_emptyA7c300ba(void);
void w2d_emptyA7c300bf(void);

/* dlane19_b_peace.c */
void w2d_openPeaceOfferDialog(uint8_t *game, uint8_t *locked);
void w2d_acceptPeaceOffer(uint8_t *game);
void w2d_refusePeaceOffer(const uint8_t *game, uint8_t *locked);
void w2d_peaceOfferLegal(void);
int16_t w2d_peaceOfferEvent(const int16_t *event, const uint8_t *locked);
void w2d_peaceOfferCursor(void);
void w2d_peaceOfferPrePost(int16_t phase);
void w2d_peaceOfferDraw(void);

#endif
