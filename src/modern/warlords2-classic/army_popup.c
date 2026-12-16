#include "army_stack_dialogs.h"

/* 740d:1486: the 240x128 floating popup's rectangle for a point on the map view,
 * its left edge on an 8-pixel column and the whole box kept inside the view. The
 * sums are 16-bit, as in the original. */
void w2c_clampPopupCoordsToMapView(int16_t rect[4], int16_t x, int16_t y)
{
    int16_t left = (int16_t)(((int16_t)(x + 4) >> 3) * 8);
    if (left < 0x79)
        left = 0x78;
    if (left > 0x207)
        left = 0x208;
    if (y < 0x41)
        y = 0x40;
    if (y > 0x19d)
        y = 0x19e;
    rect[0] = (int16_t)(left - 0x78);
    rect[1] = (int16_t)(y - 0x40);
    rect[2] = 0xf0;
    rect[3] = 0x80;
}
