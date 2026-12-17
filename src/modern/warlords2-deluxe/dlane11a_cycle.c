#include "dlane11a.h"
#include <string.h>

/* The live cycler rotates a display palette in memory; the original reads and writes the DAC
 * through _xGetPalettePortion, _xSetPalettePortion and _xSetRGB. The checker models the DAC as a
 * 768-byte block behind those stubs. The adapter lends that block to the live function as the
 * palette and takes the BIOS clock from the original _fg_getclock. The original leaves AX
 * undefined at its end, so the result is not compared. */
void w2d_xUpdateColorCycleBlocks(uint8_t *cycles, uint8_t *dac)
{
    W2DPaletteCycles state;
    W2DDisplayPalette palette;
    memcpy(&state, cycles, sizeof state);
    memcpy(palette.colors, dac, sizeof palette.colors);
    memset(palette.attributes, 0, sizeof palette.attributes);
    (void)w2d_xUpdateColorCycle(&state, &palette, W2D_CALL(w2d_l11_aClock)());
    memcpy(cycles, &state, sizeof state);
    memcpy(dac, palette.colors, sizeof palette.colors);
}
