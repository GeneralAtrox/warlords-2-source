#ifndef WARLORDS2_DELUXE_DLANE18_D_H
#define WARLORDS2_DELUXE_DLANE18_D_H

#include <stdint.h>

#include "dlane18_d_calls.h"

/* Lane 18 group d (research/check-specs-deluxe-lane18d.tsv): the items report dialog (overlay segment 8f1a),
   where an item lies, and the hero level dialog's handlers (overlay segment 9056) of Deluxe 2.2.4. Each routine
   takes the original's globals as blocks in the original byte layout; the original callees are bound through
   dlane18_d_calls.c. game is the game-state segment 3ba8, armies the army table (segment 2dc1 from 0x8880),
   strings and help_strings the text file handles ds:0x00af and ds:0x00b1, text the 80-byte buffer ds:0x99ee,
   event the dialog event (word 0 its type, word 1 its message). */

/* dlane18_d_items.c */
uint8_t w2d_itemLocation(int16_t item, int16_t *x, int16_t *y, const uint8_t *game, const uint8_t *armies);
void w2d_openItemsReportDialog(const uint8_t *game, const int16_t *strings, uint8_t *text);
void w2d_drawItemsReportDialog(const uint8_t *game, const int16_t *strings, uint8_t *text);
void w2d_closeItemsReportDialog(void);
void w2d_showItemsReportHelp(const int16_t *help_strings);
void w2d_itemsReportLegal(void);
int16_t w2d_itemsReportEvent(const int16_t *event, const int16_t *help_strings);
void w2d_itemsReportCursor(void);
void w2d_itemsReportPrePost(int16_t phase);
void w2d_itemsReportDraw(void);

/* dlane18_d_level.c */
void w2d_heroLevelLegal(void);
int16_t w2d_heroLevelEvent(const int16_t *event);
void w2d_heroLevelCursor(void);
void w2d_heroLevelPrePost(int16_t phase);
void w2d_heroLevelDraw(void);

#endif
