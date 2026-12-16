#ifndef WARLORDS2_CLASSIC_LANE6_BUY_H
#define WARLORDS2_CLASSIC_LANE6_BUY_H

#include <stdint.h>

/* The buy-production dialog (7087, WARLORD2.EXE 1.02) in block form; state and cities as in lane6_city.h. */

/* 7087:1112: Chooses the slot to buy into and draws the dialog again. */
void w2c_selectBuyProductionSlot(int16_t slot, uint8_t *state);
/* 7087:0eca: Sorts the city's production, closes the dialog and goes back to the buying mode. */
void w2c_closeBuyProductionDialog(const uint8_t *state);
/* 7087:0978: Opens the dialog on the first empty slot after a filled one, else slot 0. */
void w2c_openBuyProductionDialog(uint8_t *state, const uint8_t *cities);

#endif
