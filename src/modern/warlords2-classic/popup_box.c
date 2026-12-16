#include "popup_box.h"
#include "lane7_calls.h"
#include <string.h>

#define UNDER_PICTURE 0x31254494u
#define POPUP_PICTURE 0x312554a8u
#define POPUP_MASK 0x3125546du

int w2c_popupCover(uint8_t *popup, const uint8_t *rectangle)
{
    uint8_t *under = popup + POPUP_UNDER;
    int16_t x = l4_word(rectangle, 0), y = l4_word(rectangle, 2), width = l4_word(rectangle, 4),
        height = l4_word(rectangle, 6);
    if (!W2C_CALL(w2c_l4BoxAlloc)(UNDER_PICTURE, width, height)) return 0;
    W2C_CALL(w2c_l4MouseHide)();
    for (int i = 0; i < l4_planes(under); ++i)
        l4_putLong(under, L4_PLANE_AT + 4 * i, W2C_CALL(w2c_l4LockPlane)(l4_long(under, L4_PLANE_HANDLES + 4 * i)));
    W2C_CALL(w2c_l4CopyRect)(L4_SCREEN, x, y, width, height, UNDER_PICTURE, 0, 0);
    for (int i = 0; i < l4_planes(under); ++i) W2C_CALL(w2c_l4MemUnlock)(l4_long(under, L4_PLANE_HANDLES + 4 * i));
    memcpy(popup, rectangle, 8);
    memcpy(popup + POPUP_AT_X, rectangle, 4);
    return 1;
}

void w2c_popupBackground(const uint8_t *popup, const uint8_t *size, int16_t picture)
{
    int16_t from_x = l4_word(size, 0), from_y = l4_word(size, 2);
    W2C_CALL(w2c_l4LoadPicture)(picture);
    W2C_CALL(w2c_l7CopyMasked)(POPUP_PICTURE, from_x, from_y, l4_word(size, 4), l4_word(size, 6), L4_SCREEN,
        l4_word(popup, POPUP_AT_X), l4_word(popup, POPUP_AT_Y), POPUP_MASK, from_x, from_y);
}

int16_t w2c_popupMiddle(const uint8_t *popup)
{
    return (int16_t)(l4_word(popup, POPUP_X) + l4_word(popup, POPUP_WIDTH) / 2 - 8);
}
