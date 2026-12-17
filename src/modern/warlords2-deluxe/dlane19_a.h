#ifndef WARLORDS2_DELUXE_DLANE19_A_H
#define WARLORDS2_DELUXE_DLANE19_A_H

#include <stdint.h>

#include "dlane19_a_calls.h"

/* Lane 19 group a (research/check-specs-deluxe-lane19a.tsv): the diplomacy dialog and diplomacy rules of overlay
   segment 7d9b, Deluxe 2.2.4. Each routine takes the original's globals as blocks in the original byte layout; the
   original callees are bound through dlane19_a_calls.c. game is the game-state segment 3ba8, viewer the viewing
   side ds:0x783b, mode the report mode byte ds:0x1266, opened ds:0x37e2, file and strings the text handle ds:0x00af,
   text the 80-byte buffer ds:0x99ee, event the dialog event (word 0 its type, word 1 its message, words 7-8 x, y). */

/* dlane19_a_dialog.c */
void w2d_showDiplomacyProposals(const int16_t *enabled, uint8_t *mode);
void w2d_drawDipact(int16_t mode, const int16_t *opened, const int16_t *file, const int16_t *viewer,
    const uint8_t *game);
void w2d_switchToDiplomacyReport(void);
void w2d_proposeDiplomacyStanding(int16_t level, int16_t column, const int16_t *viewer, const uint8_t *game);
void w2d_msgDiplomacyOffer(int16_t side, int16_t other, int16_t level, uint8_t *game, const uint8_t *mode);
void w2d_diplomacyLegal(void);
int16_t w2d_diplomacyEvent(const int16_t *event, const int16_t *viewer, const uint8_t *game);
void w2d_diplomacyCursor(void);
void w2d_diplomacyPrePost(int16_t phase);
void w2d_diplomacyDraw(void);
void w2d_redrawDiplomacyDialog(const uint8_t *mode);

/* dlane19_a_rules.c */
void w2d_arrangeSidesByReputation(int16_t *count, int16_t *order, int16_t *slots, const uint8_t *game);
void w2d_checkTurnDiplomacy(uint8_t *game, const int16_t *strings, uint8_t *text);

#endif
