#ifndef WARLORDS2_CLASSIC_MAP_POPUPS_H
#define WARLORDS2_CLASSIC_MAP_POPUPS_H

#include <stdint.h>

/* The popup on the map (740d, WARLORD2.EXE 1.02): what a click on a square does or shows. popup is ds:0x4488, the
 * popup's rectangle, its corner and the picture of what it covers; layout is ds:0x1030. */

/* 740d:0000: A click on the square: the left button does what the pointer shows, the right one tells what is there. */
void w2c_clickTacticalSquare(int16_t x, int16_t y, int16_t button, const uint8_t *map, const uint8_t *scenario,
    const uint8_t *seen, uint8_t *popup_open, uint8_t *panning, uint8_t *work);
/* 740d:0a1c: A signpost's two lines. */
void w2c_openSignpostPopup(int16_t x, int16_t y, uint8_t *popup, const uint8_t *layout, uint8_t *work);
/* 740d:1201: An empty popup; what lies under it is kept. */
void w2c_openFloatingPopupBox(int16_t x, int16_t y, int16_t on_map, uint8_t *popup, const uint8_t *layout,
    uint8_t *work);
/* 740d:131a: Where a popup goes: round the point, or the square when on_map is set, but whole on the screen. box is
 * all of it, inside is one pixel in, text five. */
void w2c_measureFloatingPopupBox(uint8_t *box, uint8_t *inside, uint8_t *text, int16_t x, int16_t y,
    int16_t on_map, const uint8_t *scenario);

#endif
