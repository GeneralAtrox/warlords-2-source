#include "lane8_e_calls.h"

W2C_CALLEE_HOOK(void, w2c_l8eDrawPaddedRomText, (int16_t column, int16_t row, const uint8_t *text, int16_t color,
    int16_t inverse, int16_t width))
W2C_CALLEE_HOOK(void, w2c_l8eDrawRomText, (int16_t column, int16_t row, const uint8_t *text, int16_t color,
    int16_t inverse))
W2C_CALLEE_HOOK(void, w2c_l8eDrawRomNumber, (int16_t column, int16_t row, int16_t value, int16_t digits,
    int16_t color, int16_t inverse))
W2C_CALLEE_HOOK(void, w2c_l8eDrawRomGlyph, (int16_t column, int16_t row, int16_t ch, int16_t color,
    int16_t inverse))
W2C_CALLEE_HOOK(int16_t, w2c_l8eReadKey, (int16_t wait))
W2C_CALLEE_HOOK(int16_t, w2c_l8eMouseButtons, (void))
W2C_CALLEE_HOOK(void, w2c_l8eRestorePopupUnder, (void))
W2C_CALLEE_HOOK(void, w2c_l8eOrderAtCursor, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8eBeginMapPan, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8eMakeRect, (uint8_t *rect, int16_t x, int16_t y, int16_t width, int16_t height))
W2C_CALLEE_HOOK(void, w2c_l8eViewRect, (uint8_t *rect))
W2C_CALLEE_HOOK(int16_t, w2c_l8eMouseInRect, (const uint8_t *rect))
W2C_CALLEE_HOOK(void, w2c_l8eSetArmyDestination, (int16_t a, int16_t b))
W2C_CALLEE_HOOK(void, w2c_l8eDrawTileInfo, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8eOpenPopupBox, (int16_t x, int16_t y, int16_t kind))
W2C_CALLEE_HOOK(void, w2c_l8eOpenCityPopup, (int16_t city))
W2C_CALLEE_HOOK(void, w2c_l8eOpenArmyPopup, (int16_t x, int16_t y, int16_t button))
W2C_CALLEE_HOOK(void, w2c_l8eStackPanelClick, (int16_t x, int16_t y, int16_t slot))
W2C_CALLEE_HOOK(int16_t, w2c_l8eRunMenu, (int16_t mode))
W2C_CALLEE_HOOK(void, w2c_l8eCityProdSlotClick, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8eCityMapClick, (int16_t x, int16_t y, int16_t button))
W2C_CALLEE_HOOK(void, w2c_l8eHeroItemWindow, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8eHeroMapClick, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8eTwoLinePopup, (const uint8_t *top, const uint8_t *bottom))
W2C_CALLEE_HOOK(void, w2c_l8eHistoryAtCursor, (int16_t step))
