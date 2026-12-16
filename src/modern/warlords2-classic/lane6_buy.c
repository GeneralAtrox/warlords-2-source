#include "lane6_buy.h"
#include "lane6_city.h"
#include "lane6_calls.h"

/* The buy-production dialog (7087, WARLORD2.EXE 1.02). W3 0.10b: War3/Citydlg.cpp (buy production). */

void w2c_selectBuyProductionSlot(int16_t slot, uint8_t *state)
{
    l6_put(state, L6_CD_SLOT, slot);
    W2C_CALL(w2c_l6BuyDraw)(1);
    W2C_CALL(w2c_l6BuyLooks)();
}

void w2c_closeBuyProductionDialog(const uint8_t *state)
{
    W2C_CALL(w2c_l6SortProduction)(l6_word(state, L6_CD_CITY));
    W2C_CALL(w2c_l6DialogClose)();
    w2c_switchCityDialogToBuildMode(state);
}

/* The slot after the last filled one, counting down from slot 3; slot 0 when none fits. */
void w2c_openBuyProductionDialog(uint8_t *state, const uint8_t *cities)
{
    const int8_t *types = (const int8_t *)(cities + L6_CITY_BYTES * l6_word(state, L6_CD_CITY) + L6_CITY_TYPES);
    int slot = 3;
    while (slot != 0 && !(types[slot] < 0 && types[slot - 1] >= 0)) --slot;
    l6_put(state, L6_CD_SLOT, slot);
    W2C_CALL(w2c_l6DialogOpen)(0xb);
    W2C_CALL(w2c_l6BuyDraw)(0);
    W2C_CALL(w2c_l6UseScreen)(0x17);
    W2C_CALL(w2c_l6BuyLooks)();
}
