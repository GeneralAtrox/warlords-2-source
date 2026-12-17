#ifndef WARLORDS2_DELUXE_DLANE22_E_H
#define WARLORDS2_DELUXE_DLANE22_E_H

#include <stdint.h>

#include "dlane22_e_calls.h"

/* Lane 22 group e (research/check-specs-deluxe-lane22e.tsv): SVGA dialog handlers of Deluxe 2.2.4 segments 8ece (the
   hero list, dialog 0x12) and 9095 (the pick list, dialog 3, and the query that fills it). Each routine takes the
   original's globals as blocks in the original byte layout; the original callees are bound through
   dlane22_e_calls.c. event is a dialog event (word 0 its type, word 1 its message, word 3 a list box's line). */

/* dlane22_e_herolst.c */
void w2d_herolstLegal(void);
int16_t w2d_herolstEvent(const int16_t *event);
void w2d_herolstCursor(void);
void w2d_herolstPrePost(int16_t phase);
void w2d_herolstDraw(void);

/* dlane22_e_picklist.c: heading the title ds:0x87aa, chosen the far routine ds:0x87be (offset, segment), selected
   ds:0x87c2, count ds:0x87c4, first ds:0x87d0, names ds:0x87d2 (32 bytes each). */
void w2d_openPickList(uint16_t offset, uint16_t segment, const uint8_t *title, int16_t selection,
    uint8_t *heading, uint16_t *chosen, int16_t *first, int16_t *selected);
void w2d_fillPickListBox(const int16_t *count, const uint8_t *names);
void w2d_pickListChoose(const int16_t *selected);
void w2d_pickListCancel(void);
void w2d_pickListLegal(void);
int16_t w2d_pickListEvent(const int16_t *event, int16_t *selected);
void w2d_pickListCursor(void);
void w2d_pickListPrePost(int16_t phase);
void w2d_pickListDraw(void);

/* dlane22_e_items.c: game the game-state segment 3ba8, armies the army bank 2dc1:0x8880, frame the original's
   94-byte stack frame (bp-0x5e..bp-1), count ds:0x87c4, list ds:0x8b92 (30 slots), names ds:0x87d2. */
void w2d_buildPickList(int16_t mode, int16_t x, int16_t y, uint16_t offset, uint16_t segment,
    const uint8_t *game, const uint8_t *armies, uint8_t *frame, uint8_t *count, uint8_t *list, uint8_t *names);

#endif
