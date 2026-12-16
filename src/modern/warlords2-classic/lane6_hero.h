#ifndef WARLORDS2_CLASSIC_LANE6_HERO_H
#define WARLORDS2_CLASSIC_LANE6_HERO_H

#include <stdint.h>

/* The hero and items dialog (6c1b, WARLORD2.EXE 1.02) in block form.
 * hero is ds:0xd68: how many heroes, the one shown and the item mode (0 carried, 1 on the ground).
 * window is ds:0x4408: the items above, at and below the window; count is ds:0x482e, list ds:0x4bfc. */

/* 6c1b:0b5b: Shows the next hero. */
void w2c_selectNextHeroInDialog(uint8_t *hero);
/* 6c1b:0b8a: Shows the hero before. */
void w2c_selectPrevHeroInDialog(uint8_t *hero);
/* 6c1b:0bbd: Moves the item window up one item. */
void w2c_scrollHeroItemsUp(uint8_t *window);
/* 6c1b:0bf1: Moves the item window down one item. */
void w2c_scrollHeroItemsDown(uint8_t *window, const uint8_t *count);
/* 6c1b:0fc2: Shows the carried items, the window on the first that is carried. */
void w2c_switchHeroItemsToCarriedMode(uint8_t *hero, uint8_t *window, const uint8_t *count, const uint8_t *list,
    const uint8_t *items);
/* 6c1b:1037: Shows the items on the ground, the window on the first that lies there. */
void w2c_switchHeroItemsToPickupMode(uint8_t *hero, uint8_t *window, const uint8_t *count, const uint8_t *list,
    const uint8_t *items);
/* 6c1b:115e: Shows the hero nearest the map click. */
void w2c_clickHeroOnStrategicMap(int16_t x, int16_t y, uint8_t *hero, const uint8_t *heroes, const uint8_t *armies);
/* 6c1b:0b2d: Counts the income again, closes the dialog and checks the item quests. */
int16_t w2c_closeHeroInspectDialog(void);

enum { L6_HERO_COUNT = 0, L6_HERO_INDEX = 2, L6_HERO_MODE = 4, L6_WINDOW_ABOVE = 0, L6_WINDOW_AT = 2, L6_WINDOW_BELOW = 4,
    L6_ITEM_BYTES = 29, L6_ITEM_PLACE = 0x16, L6_ARMY_BYTES = 22 };

#endif
