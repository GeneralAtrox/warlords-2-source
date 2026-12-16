#ifndef WARLORDS2_CLASSIC_LANE8_E_MAP_MOUSE_H
#define WARLORDS2_CLASSIC_LANE8_E_MAP_MOUSE_H

#include <stdint.h>

/* 1726:0009 (WARLORD2.EXE 1.02) in block form, as the main loop 18a9:000e calls it (with 0): a mouse press
 * on the game screen. held is ds:0x166c; state is ds:0x1172, five words: an order waiting for the button to
 * come up, a popup box open, a map pan, the press counter, a spare flag. count and records are the screen's
 * mouse areas (count words, 14-byte areas: kind, live, box x, y, width, height, a map box flag), the ones the
 * far pointer ds:0x4c40 leads to. view is the tactical map's corner (3c04:0x175, x then y), shift the BIOS
 * keyboard flags (0:0x417), texts the popup lines at ds:0x117c. work holds the mouse place (+0) and an area's
 * box (+4) while the press is handled, zero before and after. Returns the key of a menu item picked, or 0. */
int16_t w2c_handleGameMousePress(const uint8_t *held, uint8_t *state, const uint8_t *count, const uint8_t *records,
    const uint8_t *view, const uint8_t *shift, const uint8_t *texts, uint8_t *work);

#endif
