#ifndef WARLORDS2_CLASSIC_COMBAT_DIALOGS_H
#define WARLORDS2_CLASSIC_COMBAT_DIALOGS_H

#include <stdint.h>

#include "game_logic.h"

/* Lane 3 in-game dialogs (WARLORD2.EXE 1.02), shared by WAR2 and the comparison library.
 * A dialog's state lives in the original's globals; these functions take them as C
 * variables and reach the screen only through W2cDialogOps: the dialog's own drawing
 * routine (called with 1 for a redraw of its changing parts) and the button looks
 * (18a9:066e through W2cButtonOps.look). */
typedef struct {
    void *context;
    void (*draw)(void *context, int redraw);
    const W2cButtonOps *buttons;
} W2cDialogOps;

/* Fighting Order (overlay 6a89). The order is the current side's row of 29 ranks
 * (3c04:0x60b + side * 29: order[type] is the rank of army type `type`; the default
 * row is 3c04:0x6f3). `selected` is the rank picked in the dialog (DS 0xd56), -1 for
 * none. The dialog shows ranks 0..26 (buttons 0x1ae..0x1c8). Swaps assume the order
 * is a permutation, as it always is in play: a rank that is missing leaves the order
 * unchanged, where the original would reuse a stale register as the index. */
enum { W2C_FIGHT_TYPES = 29, W2C_FIGHT_SHOWN = 27, W2C_FIGHT_LAST_SHOWN = 26 };

/* The index of the type holding `rank`, W2C_FIGHT_TYPES when none does. */
int w2c_fightingOrderFind(const uint8_t *order, int rank);
/* 6a89:1067: OK, Cancel, Default normal; Earlier (0x1ac) and Later (0x1ad) by `selected`;
 * the 27 rank buttons normal. */
void w2c_setFightingOrderLooks(int16_t selected, const W2cButtonOps *buttons);
/* 6a89:11af and 1294: the selected rank swaps with the one before or after it and stays
 * selected; then the dialog redraws and its looks are set. */
void w2c_moveFightingOrderSlotEarlier(uint8_t *order, int16_t *selected, const W2cDialogOps *ui);
void w2c_moveFightingOrderSlotLater(uint8_t *order, int16_t *selected, const W2cDialogOps *ui);
/* 6a89:1379: a rank button. With none selected it is selected; the selected one again
 * clears the selection; another swaps the two ranks and clears it. */
void w2c_selectOrSwapFightingOrderSlot(uint8_t *order, int16_t *selected, int16_t rank, const W2cDialogOps *ui);
/* 6a89:116a: the default order replaces the side's, nothing selected. */
void w2c_resetDefaultFightingOrder(uint8_t *order, const uint8_t *defaults, int16_t *selected,
                                   const W2cDialogOps *ui);

/* Stack bonus list (89e0:1e3b-1fd2). `top` is the first line shown (DS 0x67d8); six
 * lines show at once. */
enum { W2C_BONUS_PAGE = 6, W2C_BONUS_LAST_TOP = 0x15, W2C_BONUS_LINES = 0x1b };
/* 89e0:1f51: Close normal; line and page up (0x1eb, 0x1ed) greyed at the top, line and
 * page down (0x1ec, 0x1ee) greyed once the last line shows. */
void w2c_setStackBonusDialogLooks(int16_t top, const W2cButtonOps *buttons);
/* 89e0:1ed3, 1ee9, 1eff, 1f26: move the list, redraw it and set the looks. */
void w2c_scrollStackBonusLineUp(int16_t *top, const W2cDialogOps *ui);
void w2c_scrollStackBonusLineDown(int16_t *top, const W2cDialogOps *ui);
void w2c_scrollStackBonusPageUp(int16_t *top, const W2cDialogOps *ui);
void w2c_scrollStackBonusPageDown(int16_t *top, const W2cDialogOps *ui);

#endif
