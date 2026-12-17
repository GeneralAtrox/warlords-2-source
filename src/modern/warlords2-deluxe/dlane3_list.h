#ifndef W2D_DLANE3_LIST_H
#define W2D_DLANE3_LIST_H

#include <stdint.h>

/* The list of army types (77bb, W2.EXE 2.2.4; dialog 0xd): six rows from top, ds:0x8050, in the side's order. */

/* 77bb:015e: Draws the six rows: picture, name, strength, moves, what the type can do, and the same in words.
 * again puts the background back first. scratch is the text ds:0x99ee, record 62 bytes left 0. */
void w2d_drawArmyTypeList(uint8_t again, const uint8_t *top, const uint8_t *side, const uint8_t *state,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record);
/* 77bb:0000: Opens the list at its top. */
void w2d_openArmyTypeList(uint8_t *top, const uint8_t *side, const uint8_t *state, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record);
/* 77bb:005a: The list's legal handler. */
void w2d_armyTypeListLegal(void);
/* 77bb:013d: Scrolls the list to a row, unless it is there. */
void w2d_scrollArmyTypeList(int16_t row, uint8_t *top, const uint8_t *side, const uint8_t *state,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record);
/* 77bb:0125: Closes the list and redraws the main screen. */
void w2d_closeArmyTypeList(void);
/* 77bb:0070: The list's event handler: the help key, the close button and the scroll bar. */
int16_t w2d_armyTypeListEvent(const uint8_t *event, uint8_t *top, const uint8_t *side, const uint8_t *state,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record);
/* 77bb:00c7: The list's cursor handler: the arrow. */
void w2d_armyTypeListCursor(void);
/* 77bb:00d4: The list's pre and post handler: help page 13, and the legal handler when it is on top again. */
void w2d_armyTypeListPrePost(int16_t message);
/* 77bb:0120: The list's draw handler: nothing, the list is drawn when it opens. */
void w2d_armyTypeListDraw(void);

#endif
