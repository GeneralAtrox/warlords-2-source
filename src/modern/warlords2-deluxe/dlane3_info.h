#ifndef W2D_DLANE3_INFO_H
#define W2D_DLANE3_INFO_H

#include <stdint.h>

/* What the map popups show: an army type, an army, a stack, a city, a site and a signpost (643e, W2.EXE 2.2.4).
 * abilities is ds:0x8160, six bytes an army type; ability_rects ds:0x2a86, their pictures. work is 64 bytes for a
 * text, left 0. */

/* 643e:035f: Opens the army popup (dialog 0x20) and shows a type that can be built: name, picture, strength,
 * moves, time, cost and what it can do. */
void w2d_drawArmyTypePopupBody(int16_t type, int16_t time, int16_t strength, int16_t cost, int16_t moves,
    int16_t x, int16_t y, uint8_t *popup, const uint8_t *view, const uint8_t *side, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *work);
/* 643e:055a: Opens the army popup and shows an army in play; number is a hero's number, or how many armies of the
 * type there are, drawn as up to four marks. Type -1 shows nothing. */
void w2d_drawLiveArmyPopupBody(int16_t type, int16_t moves, int16_t strength, int16_t upkeep, int16_t remain,
    int16_t number, int16_t x, int16_t y, uint8_t *popup, const uint8_t *view, const uint8_t *side,
    const uint8_t *abilities, const uint8_t *ability_rects, const uint8_t *group_rects, uint8_t *work);
/* 643e:0825: Opens the signpost popup (dialog 0x1f) with the two lines of the sign on the square. text is 100
 * bytes for them, left 0. */
void w2d_openSignpostPopup(int16_t x, int16_t y, uint8_t *popup, const uint8_t *state, const uint8_t *view,
    uint8_t *text);
/* 643e:08e0: The armies on a square, in a row across the popup. list is ds:0x8008, the far pointers to them, all
 * into armies. */
void w2d_openTileStackPopup(int16_t x, int16_t y, const uint8_t *popup, const uint8_t *list,
    const uint8_t *armies, const uint8_t *state);
/* 643e:09d0: A city in the popup: its name, then its owner's shields, income and defence, or that it is razed; and
 * the big shield of the side whose capital it is. */
void w2d_drawCityTilePopup(int16_t city, const uint8_t *popup, const uint8_t *state, const uint8_t *tiles,
    uint8_t *work);
/* 643e:0c5c: A site in the popup: its name, and whether it is a temple or a ruin that was explored. */
void w2d_drawSiteTilePopup(int16_t site, const uint8_t *state, const uint8_t *tiles);

/* The picture for what an army type can do, if anything, at x, y. */
void w2d_drawArmyAbility(const uint8_t *abilities, const uint8_t *rects, int16_t type, int16_t x, int16_t y);

#endif
