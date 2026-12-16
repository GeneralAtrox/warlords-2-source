#ifndef WARLORDS2_CLASSIC_LANE8_E_CALLS_H
#define WARLORDS2_CLASSIC_LANE8_E_CALLS_H

#include "block_hooks.h"

/* The original routines the Lane 8 batch e code calls (WARLORD2.EXE 1.02) that had no hook yet.
 * The ROM-font routines draw with the BIOS 8x8 font at a text column and a pixel row. */
W2C_CALLEE(void, w2c_l8eDrawPaddedRomText, (int16_t column, int16_t row, const uint8_t *text, int16_t color,
    int16_t inverse, int16_t width));  /* 5c52:0000 */
W2C_CALLEE(void, w2c_l8eDrawRomText, (int16_t column, int16_t row, const uint8_t *text, int16_t color,
    int16_t inverse));  /* 5c52:005a */
W2C_CALLEE(void, w2c_l8eDrawRomNumber, (int16_t column, int16_t row, int16_t value, int16_t digits,
    int16_t color, int16_t inverse));  /* 5c52:0099 */
W2C_CALLEE(void, w2c_l8eDrawRomGlyph, (int16_t column, int16_t row, int16_t ch, int16_t color,
    int16_t inverse));  /* 5c52:0144 */
W2C_CALLEE(int16_t, w2c_l8eReadKey, (int16_t wait));  /* 7ecb:020d: the next key, 0 for none */


/* The game screen's mouse areas and what a press in each one starts. */
W2C_CALLEE(int16_t, w2c_l8eMouseButtons, (void));  /* 22bf:0944: 1 left, 2 right, 0 none */
W2C_CALLEE(void, w2c_l8eRestorePopupUnder, (void));  /* 740d:11cf: takes a popup box away */
W2C_CALLEE(void, w2c_l8eOrderAtCursor, (int16_t x, int16_t y));  /* 8065:0b3b */
W2C_CALLEE(void, w2c_l8eBeginMapPan, (int16_t x, int16_t y));  /* 8065:0e04 */
W2C_CALLEE(void, w2c_l8eMakeRect, (uint8_t *rect, int16_t x, int16_t y, int16_t width,
    int16_t height));  /* 216d:002e */
W2C_CALLEE(void, w2c_l8eViewRect, (uint8_t *rect));  /* 24b0:0137: a map area's box on the screen */
W2C_CALLEE(int16_t, w2c_l8eMouseInRect, (const uint8_t *rect));  /* 22bf:08b1 */
W2C_CALLEE(void, w2c_l8eSetArmyDestination, (int16_t a, int16_t b));  /* 1c8c:0007 */
W2C_CALLEE(void, w2c_l8eDrawTileInfo, (int16_t x, int16_t y));  /* 8961:0227 */
W2C_CALLEE(int16_t, w2c_nearestCityBlocks, (int16_t x, int16_t y, int16_t owner,
    int16_t visibleOnly));  /* 828e:04fa, hook in pilot_zh.c */
W2C_CALLEE(int16_t, w2c_cityVisibleAb5, (int16_t mode, int16_t x, int16_t y));  /* 8611:15ff, pilot_ab5.c */
W2C_CALLEE(void, w2c_l8eOpenPopupBox, (int16_t x, int16_t y, int16_t kind));  /* 740d:1201 */
W2C_CALLEE(void, w2c_l8eOpenCityPopup, (int16_t city));  /* 740d:0c73 */
W2C_CALLEE(void, w2c_l8eOpenArmyPopup, (int16_t x, int16_t y, int16_t button));  /* 740d:0000 */
W2C_CALLEE(void, w2c_l8eStackPanelClick, (int16_t x, int16_t y, int16_t slot));  /* 89e0:0ad9 */
W2C_CALLEE(int16_t, w2c_l8eRunMenu, (int16_t mode));  /* 2372:00f0: the picked item's key, or 0 */
W2C_CALLEE(void, w2c_l8eCityProdSlotClick, (int16_t x, int16_t y));  /* 7204:1c35 */
W2C_CALLEE(void, w2c_l8eCityMapClick, (int16_t x, int16_t y, int16_t button));  /* 7204:1afa */
W2C_CALLEE(void, w2c_l8eHeroItemWindow, (int16_t x, int16_t y));  /* 6c1b:11dc */
W2C_CALLEE(void, w2c_l8eHeroMapClick, (int16_t x, int16_t y));  /* 6c1b:115e */
W2C_CALLEE(void, w2c_l8eTwoLinePopup, (const uint8_t *top, const uint8_t *bottom));  /* 740d:10e1 */
W2C_CALLEE(void, w2c_l8eHistoryAtCursor, (int16_t step));  /* 6d51:0908 */

#endif
