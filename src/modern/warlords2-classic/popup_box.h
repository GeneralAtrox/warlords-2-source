#ifndef WARLORDS2_CLASSIC_POPUP_BOX_H
#define WARLORDS2_CLASSIC_POPUP_BOX_H

#include <stdint.h>

/* The parts every map popup has (740d, WARLORD2.EXE 1.02). popup, from ds:0x4488: the rectangle, its corner again,
 * and the picture of what it covers. */
enum { POPUP_X = 0, POPUP_Y = 2, POPUP_WIDTH = 4, POPUP_HEIGHT = 6, POPUP_AT_X = 8, POPUP_AT_Y = 10, POPUP_UNDER = 12 };
/* layout, from ds:0x1030: a city's two icons and where they go, then the backgrounds' corners and sizes. */
enum { POPUP_ICONS = 0, POPUP_ICONS_AT = 0x10, POPUP_SMALL = 0x18, POPUP_LARGE = 0x20 };

/* Puts away what lies under the rectangle and makes it the popup; 0 when there is no memory for that. */
int w2c_popupCover(uint8_t *popup, const uint8_t *rectangle);

/* The popup's background out of the picture. */
void w2c_popupBackground(const uint8_t *popup, const uint8_t *size, int16_t picture);

/* The popup's middle for text. */
int16_t w2c_popupMiddle(const uint8_t *popup);

#endif
