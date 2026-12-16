#include "lane6_combat.h"
#include "lane6_calls.h"

/* The combat and military advisor dialogs (67cc, WARLORD2.EXE 1.02). */

void w2c_refreshAfterCombatDialog(void)
{
    W2C_CALL(w2c_l6RedrawGame)(0, 0, 0);
}

void w2c_closeMilitaryAdvisorDialog(void)
{
    W2C_CALL(w2c_l6DialogClose)();
    W2C_CALL(w2c_l6RunGame)(0, 0);
}

void w2c_showCombatBannerMessage(const uint8_t *text, const uint8_t *shown)
{
    if (l6_word(shown, 0)) W2C_CALL(w2c_l6FlashBanner)(text, 5);
}
