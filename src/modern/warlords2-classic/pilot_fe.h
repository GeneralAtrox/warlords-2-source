#ifndef WARLORDS2_CLASSIC_PILOT_FE_H
#define WARLORDS2_CLASSIC_PILOT_FE_H
#include <stdint.h>

#include "fe_devices.h"

/* Front-end functions that drive the EGA/VGA card, the mouse and the keyboard, rebuilt in block form
   on the device blocks of fe_devices.h. Globals are passed as pointers to blocks with the original byte layout. */

void w2c_waitVerticalRetrace(W2cVga *vga);
uint16_t w2c_selectVgaPlane(W2cVga *vga, int16_t plane);
uint16_t w2c_selectVgaPlaneLowBits(W2cVga *vga, int16_t plane); /* Wrong on purpose: the negative check. */
void w2c_resetVgaWriteMode(W2cVga *vga, const uint8_t *restore);
void w2c_drawRomGlyph(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                      int16_t column, int16_t row, int16_t ch, int16_t color, int16_t inverse);
void w2c_drawRomGlyphNoLatchLoad(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont,
                                 const uint8_t *restore, int16_t column, int16_t row, int16_t ch, int16_t color,
                                 int16_t inverse); /* Wrong on purpose. */
uint16_t w2c_readMouseState(W2cInput *input, const uint8_t *shift, uint8_t *position);
void w2c_drainKeyboard(W2cInput *input, uint8_t *unget);
uint16_t w2c_enableAllVgaPlanes(W2cVga *vga);
uint16_t w2c_setVgaGcMode(W2cVga *vga, int16_t mode);
void w2c_drawRomString(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                       int16_t column, int16_t row, const char *text, int16_t color, int16_t inverse);
void w2c_drawRomStringShifted(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                              int16_t column, int16_t row, const char *text, int16_t color,
                              int16_t inverse); /* Wrong on purpose. */
void w2c_setMousePosition(W2cInput *input, int16_t x, int16_t y);
void w2c_setMouseRange(W2cInput *input, int16_t left, int16_t top, int16_t right, int16_t bottom);
void w2c_showMouseCursor(W2cInput *input, int16_t show);
uint16_t w2c_readMouseMotion(W2cInput *input, uint8_t *motion);
uint16_t w2c_mouseButtons(W2cInput *input, const uint8_t *present, const uint8_t *shift, uint8_t *position);

#endif
