#ifndef WARLORDS2_CLASSIC_ARMY_INFO_POPUP_H
#define WARLORDS2_CLASSIC_ARMY_INFO_POPUP_H

#include <stdint.h>

/* The popups that tell about one army (740d, WARLORD2.EXE 1.02). popup, ds:0x4488, is the popup's rectangle, its
 * corner again and the picture of what it covers; layout is ds:0x1030; abilities, ds:0x45c4, is six bytes a type. */

/* 740d:032a: What an army type costs and can do. */
void w2c_drawArmyTypePopupBody(int16_t type, int16_t time, int16_t strength, int16_t cost, int16_t moves,
    int16_t x, int16_t y, uint8_t *popup, const uint8_t *layout, const uint8_t *abilities,
    const uint8_t *scenario, uint8_t *work);
/* 740d:0626: What one army is and has left: a hero by name (medals is then the hero's number), another with its
 * medals. */
void w2c_drawLiveArmyPopupBody(int16_t type, int16_t moves, int16_t strength, int16_t upkeep, int16_t remaining,
    int16_t medals, int16_t x, int16_t y, uint8_t *popup, const uint8_t *layout, const uint8_t *abilities,
    const uint8_t *medal_pictures, const uint8_t *scenario, uint8_t *work);

#endif
