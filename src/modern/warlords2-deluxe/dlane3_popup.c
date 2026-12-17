#include "dlane3_popup.h"
#include "dlane3_calls.h"

/* The popups' boxes and handlers. Every popup is a small window placed round a point of the map view. */

void w2d_setRect(uint8_t *rect, int16_t x, int16_t y, int16_t width, int16_t height)
{
    l3_put(rect, 0, x);
    l3_put(rect, 2, y);
    l3_put(rect, 4, width);
    l3_put(rect, 6, height);
}

static int at_least(int value, int low)
{
    return value > low ? value : low;
}

static int at_most(int value, int high)
{
    return value < high ? value : high;
}

/* Keeps the middle of a box of this size on the screen, 8 pixels of border left; view is the map view's corner. */
static void keep_on_screen(int16_t *x, int16_t *y, int width, int height, const uint8_t *view)
{
    int16_t across = (int16_t)(*x + l3_word(view, 0)), down = (int16_t)(*y + l3_word(view, 2));
    across = (int16_t)at_most(at_least(across, width / 2 + 8), 640 - width / 2);
    down = (int16_t)at_most(at_least(down, height / 2), 478 - height / 2);
    *x = (int16_t)(across - l3_word(view, 0));
    *y = (int16_t)(down - l3_word(view, 2));
}

void w2d_measureFloatingPopupBox(uint8_t *box, uint8_t *inside, uint8_t *text, int16_t x, int16_t y,
    uint8_t on_map, const uint8_t *state, const uint8_t *view)
{
    enum { width = 256, height = 75 };
    if (on_map) {
        x = (int16_t)((x - l3_word(state, 0x177)) * 40 + 36);
        y = (int16_t)((y - l3_word(state, 0x175)) * 40 + 50);
    }
    keep_on_screen(&x, &y, width, height, view);
    x = (int16_t)(x - width / 2);
    y = (int16_t)(y - height / 2);
    w2d_setRect(inside, (int16_t)(x + 1), (int16_t)(y + 1), width - 2, height - 2);
    w2d_setRect(box, x, y, width, height);
    w2d_setRect(text, (int16_t)(x + 5), (int16_t)(y + 5), width - 10, height - 10);
}

void w2d_measureArmyPopupBox(uint8_t *box, int16_t x, int16_t y, const uint8_t *view)
{
    enum { width = 240, height = 128 };
    keep_on_screen(&x, &y, width, height, view);
    w2d_setRect(box, (int16_t)(x - width / 2), (int16_t)(y - height / 2), width, height);
}

/* The popup's far handlers, by their overlay thunks. */
#define POPUP_HANDLER(offset) (0x42e30000u | (offset))

void w2d_openPopupBox(uint8_t *popup, int16_t dialog, const uint8_t *box)
{
    l3_put(popup, 0, dialog);
    W2D_CALL(w2d_l3_openAt)(dialog, l3_word(box, 0), l3_word(box, 2), POPUP_HANDLER(0x6b), 0, POPUP_HANDLER(0x5c),
        POPUP_HANDLER(0x61), POPUP_HANDLER(0x66));
    l3_put(popup, 10, l3_word(box, 0));
    l3_put(popup, 12, l3_word(box, 2));
    w2d_setRect(popup + 2, 0, 0, l3_word(box, 4), l3_word(box, 6));
}

void w2d_openFloatingPopupBox(int16_t x, int16_t y, uint8_t on_map, uint8_t *popup, const uint8_t *state,
    const uint8_t *view)
{
    uint8_t box[8], inside[8], text[8];
    w2d_measureFloatingPopupBox(box, inside, text, x, y, on_map, state, view);
    w2d_openPopupBox(popup, 0x1e, box);
}

void w2d_drawTwoLineInfoPopup(uint32_t title, uint32_t line)
{
    W2D_CALL(w2d_l3_setText)(1, title);
    W2D_CALL(w2d_l3_setText)(2, line);
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_drawTwoLineCenteredPopup(uint32_t title, uint32_t line)
{
    W2D_CALL(w2d_l3_setText)(1, title);
    W2D_CALL(w2d_l3_setText)(2, line);
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_popupLegal(void)
{
    W2D_CALL(w2d_l3_refresh)();
}

int16_t w2d_popupEvent(const uint8_t *event)
{
    switch (l3_word(event, 0)) {
    case 4:
    case 0x13:
        W2D_CALL(w2d_l3_closeDialog)();
        break;
    case 5:
        if (l3_word(event, 2) == 0xf1) W2D_CALL(w2d_l3_helpKey)();
        break;
    default:
        break;
    }
    return 0;
}

void w2d_popupCursor(void)
{
    W2D_CALL(w2d_l3_cursor)(1);
}

void w2d_popupPrePost(int16_t message, const uint8_t *popup)
{
    switch (message) {
    case 1: W2D_CALL(w2d_l3_cursorPush)(); break;
    case 2: W2D_CALL(w2d_l3_help)(l3_word(popup, 0)); break;
    case 8: W2D_CALL(w2d_l3_cursorPop)(); break;
    case 16: W2D_CALL(w2d_l3_notifyView)(); break;
    default: break;
    }
}
