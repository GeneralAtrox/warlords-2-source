#ifndef WARLORDS2_CLASSIC_LANE6_HERO_DRAW_H
#define WARLORDS2_CLASSIC_LANE6_HERO_DRAW_H

#include <stdint.h>

/* The hero dialog's opening, buttons and map, and the army picked in the hero's stack (6c1b, WARLORD2.EXE 1.02).
 * hero is ds:0xd68 (count, shown, item mode), heroes ds:0x440e (their army indices), window ds:0x4408;
 * stack is ds:0x5e1e, the far addresses armiesAtTile lists. */

/* 6c1b:10ac: Draws the strategic map with the side's heroes, the shown one highlighted. */
void w2c_drawHeroMarkersOnStrategicMap(const uint8_t *hero, const uint8_t *heroes, const uint8_t *armies);
/* 6c1b:0000: Lists the side's heroes and opens the dialog on the one nearest the map view. */
void w2c_openHeroInspectDialog(uint8_t *hero, uint8_t *heroes, uint8_t *menu_locked, const uint8_t *scenario,
    const uint8_t *armies);
/* 6c1b:0620: The dialog's buttons: next and previous hero, scrolling, drop or take. */
void w2c_setHeroInspectLooks(const uint8_t *hero, const uint8_t *window);
/* 6c1b:11dc: A click on the hero's stack: the clicked army's information, or a note when the place is empty. */
void w2c_populateHeroItemWindow(int16_t x, int16_t y, uint8_t *shown, const uint8_t *hero, const uint8_t *heroes,
    const uint8_t *stack, const uint8_t *armies);

#endif
