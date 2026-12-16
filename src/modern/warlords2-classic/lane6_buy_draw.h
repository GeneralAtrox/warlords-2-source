#ifndef WARLORDS2_CLASSIC_LANE6_BUY_DRAW_H
#define WARLORDS2_CLASSIC_LANE6_BUY_DRAW_H

#include <stdint.h>

/* The buy-production dialog's drawing and buying (7087, WARLORD2.EXE 1.02) in block form.
 * table and pointer are the army-type table's handle (ds:0xe88) and the pointer it locks into (ds:0x447c); its records are 62 bytes.
 * state and cities are as in lane6_city.h; sides are the 20-byte side records at 3c04:0x185, side the current side. */

/* 7087:11f4: Finds the n-th army type that can be bought and, if asked, shows its information. */
void w2c_getBuyableArmyTypesForCity(int16_t draw, int16_t n, uint8_t **table, uint8_t **pointer);
/* 7087:0dae: Sets the look of the buy-production buttons: the slots, and for each type whether it is held or too dear. */
void w2c_setBuyProductionLooks(const uint8_t *state, const uint8_t *cities, const uint8_t *side,
    const uint8_t *sides, uint8_t **table, uint8_t **pointer);
/* 7087:0ee3: Buys the n-th army type into the chosen slot, takes its cost and keeps the city's other orders if they
 * still fit. */
void w2c_purchaseCityProductionType(int16_t n, uint8_t *state, uint8_t *cities, const uint8_t *side,
    uint8_t *sides, const uint8_t *sideTypes, uint8_t **table, uint8_t **pointer);
/* 7087:09da: Draws the buy-production dialog: the title, the side and its gold, the four slots and the types that can
 * be bought. The sprintf calls run as the original, so their arguments show in the text drawn. */
void w2c_drawBuyProductionDialog(int16_t draw, const uint8_t *state, const uint8_t *cities, const uint8_t *side,
    const uint8_t *sides, const uint8_t *sidenames, uint8_t **table, uint8_t **pointer, uint8_t *work);

#endif
