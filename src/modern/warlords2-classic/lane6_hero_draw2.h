#ifndef WARLORDS2_CLASSIC_LANE6_HERO_DRAW2_H
#define WARLORDS2_CLASSIC_LANE6_HERO_DRAW2_H

#include <stdint.h>

/* The hero dialog itself (6c1b, WARLORD2.EXE 1.02): picture, stack, statistics and the carried items. */

/* 6c1b:00f9: Draws the shown hero: name, stack, place, statistics and level, then lists the carried items. */
void w2c_drawHeroInspectDialog(uint8_t *hero, uint8_t *window, uint8_t *menu_locked, const uint8_t *heroes,
    const uint8_t *stack, const uint8_t *picker, const uint8_t *bonus, const uint8_t *scenario,
    const uint8_t *armies, uint8_t *work);

#endif
