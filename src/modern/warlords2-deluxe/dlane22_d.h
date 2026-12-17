#ifndef WARLORDS2_DELUXE_DLANE22_D_H
#define WARLORDS2_DELUXE_DLANE22_D_H

#include <stdint.h>

#include "dlane22_d_calls.h"

/* Lane 22 group d (research/check-specs-deluxe-lane22d.tsv): the plain victory dialog of overlay segment baea and
   the network 'everyone ready' handshake of overlay segment bebe of Deluxe 2.2.4. Each routine takes the original's
   globals as blocks in the original byte layout; the original callees are bound through dlane22_d_calls.c. game is
   the game-state segment 3ba8, ready the 64-byte table at ds:0xa584 (8 players by 8 messages), event the dialog
   event (word 0 its type, word 1 its message). */

/* dlane22_d_victory.c */
int16_t w2d_victorySequenceEvent(const int16_t *event, uint8_t *game);
void w2d_victorySequenceLegal(void);
void w2d_victorySequenceCursor(void);
void w2d_victorySequencePrePost(int16_t phase);
void w2d_victorySequenceDraw(void);

/* dlane22_d_sync.c */
void w2d_waitForPlayersReady(int16_t message, uint8_t *ready);
void w2d_markPlayerReady(int16_t player, int16_t message, uint8_t *ready);

/* dlane22_d_display.c */
void w2d_invalidateMapDisplaysBlocks(uint8_t *previous, uint8_t *current);

#endif
