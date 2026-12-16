#ifndef WARLORDS2_CLASSIC_FIGHT_ORDER_SCREEN_H
#define WARLORDS2_CLASSIC_FIGHT_ORDER_SCREEN_H

#include <stdint.h>

/* The fighting order dialog (6a89, WARLORD2.EXE 1.02) round the order's handlers in fight_order_dialog.c. selected is
 * ds:0xd56; saved, ds:0xd58, points to saved_order, the order as it was when the dialog opened. */

/* 6a89:0de1: Opens the dialog and keeps the order for Cancel. */
void w2c_openFightingOrderDialog(uint8_t *menu_locked, const uint8_t *scenario, uint8_t *selected, uint8_t *saved,
    uint8_t *saved_order);
/* 6a89:0e4a: Draws the 27 army types that can fight in their order; the chosen one is lit. */
void w2c_drawFightingOrderDialog(int16_t again, const uint8_t *scenario, const uint8_t *selected, uint8_t *work);
/* 6a89:10fa: OK: the order already stands as changed; forgets the old one. */
void w2c_acceptFightingOrderDialog(const uint8_t *saved);
/* 6a89:111c: Cancel: puts the order back as it was. */
void w2c_cancelFightingOrderDialog(uint8_t *scenario, const uint8_t *saved, const uint8_t *saved_order);
/* 6a89:1475: Shows what the army type at that place can do. */
void w2c_inspectFightingOrderSlotArmy(int16_t rank, int16_t x, int16_t y, const uint8_t *popup_open,
    const uint8_t *scenario, uint8_t *work);

#endif
