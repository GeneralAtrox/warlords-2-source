#include "pilot_p.h"

W2C_CALLEE_HOOK(int16_t, w2c_lordsDistance, (int16_t x1, int16_t y1, int16_t x2, int16_t y2))
W2C_CALLEE_HOOK(int16_t, w2c_setDrawColour, (int16_t colour))
W2C_CALLEE_HOOK(void, w2c_plotDrawPixel, (int16_t x, int16_t y))

/* 1.02 1a8b:0acc (map_distance): a stub that far-calls the function pointer at ds:0x69b8 with its four
   arguments unchanged and returns the answer. Start-up (2012:0043) sets the pointer to 2012:1199, the
   straight-line distance, so the stub is that function. */
int16_t w2c_mapDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    return W2C_CALL(w2c_lordsDistance)(x1, y1, x2, y2);
}

/* 1.02 4bed:03aa (FUN_4bed_03aa): draws map cell (x, y) as a 2x2 block of pixels at (2x+400, 2y+30) on the
   mini-map, when the word at ds:0x26c2 is set. The colour is the first word of the colour block (the far
   pointer at ds:0x3f8a) when the cell's terrain byte (row of 0x70 cells, in the map segment) has a nonzero low
   five bits; otherwise it is the word picked by the signed byte at +0x6120 of the same cell offset, counted
   in words. The colour is set through 24d0:0002 and the four pixels plotted through 24d0:0065, both original
   callees until rebuilt. */
void w2c_drawMiniMapCell(int16_t x, int16_t y, const uint8_t *miniMapOn, const uint8_t *terrain,
                         const uint8_t *colours)
{
    if ((miniMapOn[0] | miniMapOn[1]) == 0)
        return;
    uint16_t cell = (uint16_t)(y * 0x70 + x);
    uint16_t at = 0;
    if ((terrain[cell] & 0x1f) == 0)
        at = (uint16_t)(2 * (int16_t)(int8_t)colours[(uint16_t)(cell + 0x6120)]);
    int16_t px = (int16_t)(x * 2 + 400), py = (int16_t)(y * 2 + 0x1e);
    W2C_CALL(w2c_setDrawColour)((int16_t)(colours[at] | colours[(uint16_t)(at + 1)] << 8));
    W2C_CALL(w2c_plotDrawPixel)(px, py);
    W2C_CALL(w2c_plotDrawPixel)((int16_t)(px + 1), py);
    W2C_CALL(w2c_plotDrawPixel)(px, (int16_t)(py + 1));
    W2C_CALL(w2c_plotDrawPixel)((int16_t)(px + 1), (int16_t)(py + 1));
}
