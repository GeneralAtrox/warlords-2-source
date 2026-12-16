#ifndef WARLORDS2_CLASSIC_MAP_VIEW_H
#define WARLORDS2_CLASSIC_MAP_VIEW_H

#include <stdint.h>

/* The 9 by 9 view of the map (8611, WARLORD2.EXE 1.02). The scenario's words 0x175 and 0x177 are the view's first row and
 * column, 0x179 and 0x17b its last, 0x17d and 0x17f the square in its middle. selected is the army group's leader, or
 * nothing; its place is its first two words. */

/* 8611:0238: Draws one square of the view again and shows it, when it is in view and not all hidden. */
void w2c_redrawSingleTacticalSquare(int16_t x, int16_t y, const uint8_t *scenario, const uint8_t *hiding,
    const uint8_t *edges, const uint8_t *columns, const uint8_t *rows);
/* 8611:0565: The view on the selected armies, or where it is. */
void w2c_centerTacticalOnSelectedOrCurrent(uint8_t **selected, const uint8_t *scenario);
/* 8611:05b4: Moves the view only when the selected armies are outside it. */
void w2c_ensureSelectedArmyOnScreen(uint8_t **selected, const uint8_t *scenario);
/* 8611:0629: The view round a square, all of it on the map, and draws it. */
void w2c_centerTacticalViewportAt(int16_t x, int16_t y, uint8_t *scenario);
/* 8611:0723: The view one square on: 0 is north, then clockwise. Not while something else has the mouse. */
void w2c_scrollTacticalViewportByEdge(int16_t direction, uint8_t *scenario, const uint8_t *scrolling,
    const uint8_t *menu_locked, const uint8_t *popup_open, const uint8_t *dragging, const uint8_t *panning);
/* 8611:07f4: The view nine squares on: 0 north, 2 east, 4 south, 6 west. */
void w2c_stepTacticalViewportPage(int16_t direction, uint8_t *scenario);
/* 8611:15ff: Whether a square is seen: of the view (mode 0), of the map (1), at a point of the view on the screen (2)
 * or of the strategic map (3). cache is the view's 81 squares, 14 the hidden ones. */
int16_t w2c_isFootprintVisibleToSide(int16_t mode, int16_t x, int16_t y, const uint8_t *scenario,
    const uint8_t *cache, const uint8_t *seen);

#endif
