#ifndef WARLORDS2_DELUXE_DLANE23_D_H
#define WARLORDS2_DELUXE_DLANE23_D_H

#include <stdint.h>

#include "dlane23_d_calls.h"

/* Lane 23 group d (research/check-specs-deluxe-lane23d.tsv): SVGA dialog handlers of Deluxe 2.2.4 segments 98ae
   (the list chooser, dialog 0x2a) and 9b74 (the game options, dialog 0x27). Each routine takes the original's
   globals as blocks in the original byte layout; the original callees are bound through dlane23_d_calls.c.
   event is a dialog event (word 0 its type, word 1 its message, word 3 a list box's line). */

/* dlane23_d_chooser.c: heading the title ds:0x8d1c, chosen the far routine ds:0x8d30 (offset, segment), selected
   ds:0x8d34, frame the fill routine's stack frame (bp-0x22..bp+0: a 33-byte name, the flag byte, one more byte). */
void w2d_openListChooser(uint16_t chosenOffset, uint16_t chosenSegment, uint16_t rowsOffset, uint16_t rowsSegment,
    const uint8_t *title, uint8_t *heading, uint16_t *chosen);
void w2d_fillListChooser(int16_t *selected, uint8_t *frame);
void w2d_listChooserChoose(const int16_t *selected);
void w2d_listChooserCancel(void);
void w2d_listChooserLegal(void);
int16_t w2d_listChooserEvent(const int16_t *event, int16_t *selected);
void w2d_listChooserCursor(void);
void w2d_listChooserPrePost(int16_t phase);
void w2d_listChooserDraw(void);

/* dlane23_d_options.c: options the dialog's 11 option bytes ds:0x8d6c. */
void w2d_openGameOptions(const uint8_t *source, uint8_t *options);
void w2d_gameOptionsLegal(const uint8_t *options);
int16_t w2d_gameOptionsEvent(const int16_t *event, uint8_t *options);
void w2d_gameOptionsCursor(void);
void w2d_gameOptionsPrePost(int16_t phase);
void w2d_gameOptionsDraw(int16_t id);

#endif
