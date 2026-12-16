#ifndef WARLORDS2_CLASSIC_LANE6_HERO_ITEMS_H
#define WARLORDS2_CLASSIC_LANE6_HERO_ITEMS_H

#include <stdint.h>

/* The hero dialog's item list (6c1b, WARLORD2.EXE 1.02): its rows, dropping and taking an item.
 * picker is ds:0x482e: the count, the names (32 bytes from +0xe) and the item list (+0x3ce). */

/* 6c1b:0d1e: The hero drops the item at the window; the list and the hero's strength are drawn again. */
void w2c_dropSelectedHeroItem(const uint8_t *hero, const uint8_t *window, const uint8_t *heroes,
    const uint8_t *picker, const uint8_t *bonus, const uint8_t *armies, uint8_t *work);
/* 6c1b:0e70: The hero takes the item at the window; the list and the hero's strength are drawn again. */
void w2c_takeSelectedGroundItem(const uint8_t *hero, const uint8_t *window, const uint8_t *heroes,
    const uint8_t *picker, const uint8_t *bonus, const uint8_t *armies, uint8_t *work);
/* 6c1b:0724: Draws the three item rows, what the item at the window does, and the carried and ground buttons. */
void w2c_drawHeroItemListRows(uint8_t *hero, const uint8_t *window, const uint8_t *picker, const uint8_t *items,
    const uint8_t *icons, uint8_t *work);

enum { L6_PICK_COUNT = 0, L6_PICK_NAMES = 0xe, L6_PICK_NAME_BYTES = 32, L6_PICK_LIST = 0x3ce, L6_ITEM_KIND = 0x14, L6_ITEM_AMOUNT = 0x15 };

#endif
