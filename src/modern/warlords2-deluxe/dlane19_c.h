#ifndef WARLORDS2_DELUXE_DLANE19_C_H
#define WARLORDS2_DELUXE_DLANE19_C_H

#include <stdint.h>

#include "dlane19_c_calls.h"

/* Lane 19 group c (research/check-specs-deluxe-lane19c.tsv): pieces of the turn sequencing segment b77b of Deluxe
   2.2.4: the army refresh before a remote side's turn, the turn order bar and the start of turn banner's dialog
   handlers. Each routine takes the original's globals as blocks in the original byte layout; the original callees
   are bound through dlane19_c_calls.c. origin is the screen origin (words ds:0x33c0, ds:0x33c2), shown the bar byte
   ds:0x1e22, game the game-state segment 3ba8, text a 20-byte text buffer, event the dialog event (word 0 its type,
   word 1 its message). */

/* dlane19_c_turn.c */
void w2d_refreshTurnArmies(void);
void w2d_clearTurnOrderBar(const int16_t *origin);
void w2d_drawTurnOrderBar(uint8_t full, uint8_t quiet, const uint8_t *shown, const int16_t *origin,
                          const uint8_t *game, uint8_t *text);

/* dlane19_c_banner.c */
void w2d_turnBannerLegal(void);
int16_t w2d_turnBannerEvent(const int16_t *event);
void w2d_turnBannerCursor(void);
void w2d_turnBannerPrePost(int16_t phase);
void w2d_turnBannerDraw(void);

#endif
