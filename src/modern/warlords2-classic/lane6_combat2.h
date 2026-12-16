#ifndef WARLORDS2_CLASSIC_LANE6_COMBAT2_H
#define WARLORDS2_CLASSIC_LANE6_COMBAT2_H

#include <stdint.h>

/* The combat summaries and the military advisor dialog (67cc, WARLORD2.EXE 1.02) in block form.
 * view is the scenario's map view, 3c04:0x175: top, left, bottom, right (words), and the place the map is scrolled to.
 * The screen driver's blit is called through the pointer at ds:0x69c8; the rebuilt code calls it directly. */

/* 67cc:1a41: Shows the combat that was seen at a map place. */
void w2c_presentObservedCombatSummary(int16_t x, int16_t y, int16_t index, const uint8_t *view,
    const uint8_t *frames);
/* 67cc:1f19: Opens the military advisor: the picture, its look and what the simulation says. */
void w2c_openMilitaryAdvisorDialog(int16_t side, int16_t target, const uint8_t *advisor, uint8_t *menu_locked);
/* 67cc:1836: Shows the battle about to be fought at a map place, unless a hidden tile or a second human side hides it. */
void w2c_presentPreCombatSummary(int16_t x, int16_t y, int16_t draw, const uint8_t *scn, const uint8_t *seen,
    const uint8_t *shown, const uint8_t *frame);

#endif
