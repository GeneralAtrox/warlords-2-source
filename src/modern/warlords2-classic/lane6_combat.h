#ifndef WARLORDS2_CLASSIC_LANE6_COMBAT_H
#define WARLORDS2_CLASSIC_LANE6_COMBAT_H

#include <stdint.h>

/* The combat and military advisor dialogs (67cc, WARLORD2.EXE 1.02) in block form. */

/* 67cc:2262: Draws the game screen again after a combat dialog. */
void w2c_refreshAfterCombatDialog(void);
/* 67cc:2050: Closes the military advisor and goes back to the game screen. */
void w2c_closeMilitaryAdvisorDialog(void);
/* 67cc:16b3: Shows a combat message on the panel when combat messages are on. */
void w2c_showCombatBannerMessage(const uint8_t *text, const uint8_t *shown);

#endif
