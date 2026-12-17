#ifndef WARLORDS2_CLASSIC_MOUSE_POINTER_H
#define WARLORDS2_CLASSIC_MOUSE_POINTER_H

#include <stdint.h>

/* 18a9:0896 (WARLORD2.EXE 1.02) in block form: the mouse pointer's shape for what is under the mouse, a
 * W2cClickMode (human_orders.h). Each block has the original's byte layout:
 *   menu       ds:0x3700, a menu is open (pointer 0)
 *   state      ds:0x1172, three words: an order waiting for the button to come up (11), a popup box, a map pan (4)
 *   busy       ds:0x166a, the event loop is busy (0)
 *   screen     ds:0x2a86, the game screen is up (0 when not)
 *   mouse      ds:0x3568, the mouse place (x, y)
 *   rects      ds:0x2aa8, three boxes (x, y, width, height): strategic map, tactical map, the panning area
 *   scenario   3c04:0, to the diplomacy table at 0x153b (levels 0xd0, side 0x110, options 0x11c/0x124/0x12c,
 *              view corner 0x175 y / 0x177 x, terrain classes 0x710)
 *   tiles      2e1d:0, 156 rows of 112 tile words; seen 29d9:0, the hidden-map bytes, 112 a row
 *   costs      ds:0x1274, twelve move cost words; status ds:0x5dfc, the selection's movement status
 *   leader     the record ds:0x5e62 points at (22 bytes), NULL with no army selected
 *   keys       0:0x417, the BIOS keyboard flags
 * The tactical map's tile goes to the live w2c_mapClickModeModifiers. */
int16_t w2c_chooseMousePointer(const uint8_t *menu, const uint8_t *state, const uint8_t *busy, const uint8_t *screen,
    const uint8_t *mouse, const uint8_t *rects, const uint8_t *scenario, const uint8_t *tiles, const uint8_t *seen,
    const uint8_t *costs, const uint8_t *status, const uint8_t *leader, const uint8_t *keys);

#endif
