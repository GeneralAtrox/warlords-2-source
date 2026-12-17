#ifndef W2D_DLANE3_POPUP_H
#define W2D_DLANE3_POPUP_H

#include <stdint.h>

/* The map popups' boxes and handlers (643e, W2.EXE 2.2.4).
 * popup is ds:0x7850: the popup's dialog, its rectangle (moved to 0, 0) and the place it was opened at.
 * view is ds:0x33c0, the corner of the map view on the screen. */

/* 643e:0000: Fills a rectangle (x, y, width, height). The original also returns the rectangle's address, which its
 * callers here do not use. */
void w2d_setRect(uint8_t *rect, int16_t x, int16_t y, int16_t width, int16_t height);
/* 643e:0dc7: Where a 256 by 75 popup goes: round the point, or the square when on_map is set, but whole on the
 * screen. box is all of it, inside one pixel in, text five. */
void w2d_measureFloatingPopupBox(uint8_t *box, uint8_t *inside, uint8_t *text, int16_t x, int16_t y,
    uint8_t on_map, const uint8_t *state, const uint8_t *view);
/* 643e:0f46: Where the 240 by 128 army popup goes: round the point but whole on the screen. */
void w2d_measureArmyPopupBox(uint8_t *box, int16_t x, int16_t y, const uint8_t *view);
/* 643e:0d47: Opens the two-line popup (dialog 0x1e) at a square or a point. */
void w2d_openFloatingPopupBox(int16_t x, int16_t y, uint8_t on_map, uint8_t *popup, const uint8_t *state,
    const uint8_t *view);
/* 643e:0cf3: A popup's heading and its line. */
void w2d_drawTwoLineInfoPopup(uint32_t title, uint32_t line);
/* 643e:0d1d: A popup's heading and its line. The same body for other callers. */
void w2d_drawTwoLineCenteredPopup(uint32_t title, uint32_t line);
/* 643e:1025: The popups' legal handler: only redraws. */
void w2d_popupLegal(void);
/* 643e:102f: The popups' event handler: the help key, and a key or the help's end closes the popup. */
int16_t w2d_popupEvent(const uint8_t *event);
/* 643e:1071: The popups' cursor handler: the arrow. */
void w2d_popupCursor(void);
/* 643e:107e: The popups' pre and post handler: the pointer is kept and put back, help for the popup's dialog, and
 * the legal handler when it is on top again. */
void w2d_popupPrePost(int16_t message, const uint8_t *popup);

/* Opens a popup dialog at a box's corner with the shared handlers below, and notes the box in popup. */
void w2d_openPopupBox(uint8_t *popup, int16_t dialog, const uint8_t *box);

#endif
