#include "ui_key_dispatch.h"
#include "lane4_calls.h"
#include "ui_button_ops.h"

enum { KEY_ESCAPE = 0x1b, KEY_DELETE = 0x153, KEY_IGNORED = 0x181, KEY_CTRL_W = 0x17, CANCEL_BUTTON = 1 };
enum { KEY_UP = 0x148, KEY_LEFT = 0x14b, KEY_RIGHT = 0x14d, KEY_DOWN = 0x150 };
enum { LOOK_HIDDEN = 0, LOOK_OFF = 2 };
enum { BUTTON_X = 6, BUTTON_Y = 8, BUTTON_WIDTH = 10, BUTTON_HEIGHT = 11 };

void w2c_rebindEnterButton(int16_t old, int16_t fresh, uint8_t *keys)
{
    for (int i = 0; l4_word(keys, i); i += 2)
        if (l4_word(keys, i) == old) {
            l4_put(keys, i, fresh);
            return;
        }
}

int16_t w2c_isEnterButton(int16_t button, const uint8_t *keys)
{
    while (l4_word(keys, 0) && l4_word(keys, 0) != button)
        keys += 2;
    return l4_word(keys, 0) != 0;
}

int16_t w2c_handleModalDialogKey(int16_t key, const uint8_t *menu_locked, uint8_t *pressed)
{
    if (!l4_word(menu_locked, 0))
        return 0;
    if (key == KEY_ESCAPE || key == KEY_DELETE) {
        l4_put(pressed, 0, W2C_CALL(w2c_l4ButtonIndex)(CANCEL_BUTTON));
        W2C_CALL(w2c_l4PressButton)(0);
    } else if (key != KEY_IGNORED)
        W2C_CALL(w2c_l4Chord)();
    return 1;
}

int16_t w2c_isCtrlWKey(int16_t key)
{
    return key == KEY_CTRL_W;
}

int16_t w2c_dispatchGameScreenShortcut(int16_t key, const uint8_t *in_game, const uint8_t *menu_locked)
{
    if (!l4_word(in_game, 0) || l4_word(menu_locked, 0))
        return 0;
    if (key >= '1' && key <= '9') {
        W2C_CALL(w2c_l4KeypadMove)(key);
        return 1;
    }
    switch (key) {
    case KEY_UP: W2C_CALL(w2c_l4ScrollView)(0); return 1;
    case KEY_RIGHT: W2C_CALL(w2c_l4ScrollView)(2); return 1;
    case KEY_DOWN: W2C_CALL(w2c_l4ScrollView)(4); return 1;
    case KEY_LEFT: W2C_CALL(w2c_l4ScrollView)(6); return 1;
    default: return 0;
    }
}

void w2c_triggerKeyboardButtonPress(int16_t hold, const uint8_t *buttons, uint8_t *pressed, uint8_t *held)
{
    const int16_t at = l4_word(pressed, 2);
    const int16_t button = l4_word(buttons, at * UI_BUTTON_BYTES);
    /* The original asks for the look again before each comparison. */
    if (W2C_CALL(w2c_l4ButtonLook)(button) == LOOK_OFF || W2C_CALL(w2c_l4ButtonLook)(button) == LOOK_HIDDEN
        || W2C_CALL(w2c_l4ButtonLook)(button) == LOOK_HIDDEN) {
        W2C_CALL(w2c_l4Chord)();
        return;
    }
    W2C_CALL(w2c_l4SetLook)(button, 0);
    if (hold) {
        l4_put(pressed, 0, at);
        l4_put(held, 0, 1);
    } else if (button)
        W2C_CALL(w2c_l4ButtonAction)(button, hold);
}

/* One rounded frame: the four sides, each followed by the two-pixel step at the corner it leads to. */
static void rounded_frame(int x, int y, int width, int height)
{
    const int16_t left = (int16_t)x, top = (int16_t)y, right = (int16_t)(x + width), bottom = (int16_t)(y + height);
    const int16_t across = (int16_t)(width - 2), down = (int16_t)(height - 2);
    W2C_CALL(w2c_l4Rule)((int16_t)(left + 1), top, across);
    W2C_CALL(w2c_l4Line)((int16_t)(right - 1), top, 2);
    W2C_CALL(w2c_l4Rule)((int16_t)(right - 1), (int16_t)(top + 1), 2);
    W2C_CALL(w2c_l4Line)(right, (int16_t)(top + 1), down);
    W2C_CALL(w2c_l4Rule)((int16_t)(right - 1), (int16_t)(bottom - 1), 2);
    W2C_CALL(w2c_l4Line)((int16_t)(right - 1), (int16_t)(bottom - 1), 2);
    W2C_CALL(w2c_l4Rule)((int16_t)(left + 1), bottom, across);
    W2C_CALL(w2c_l4Line)((int16_t)(left + 1), (int16_t)(bottom - 1), 2);
    W2C_CALL(w2c_l4Rule)(left, (int16_t)(bottom - 1), 2);
    W2C_CALL(w2c_l4Line)(left, (int16_t)(top + 1), down);
    W2C_CALL(w2c_l4Rule)(left, (int16_t)(top + 1), 2);
    W2C_CALL(w2c_l4Line)((int16_t)(left + 1), top, 2);
}

void w2c_drawGraphicUiControl(int32_t place, const uint8_t *button, const uint8_t *menu_locked, const uint8_t *keys)
{
    const int x = l4_word(button, BUTTON_X) - 2, y = l4_word(button, BUTTON_Y) - 2;
    const int width = button[BUTTON_WIDTH] + 3, height = button[BUTTON_HEIGHT] + 3;
    if (l4_long(button, UI_CAPTION))
        W2C_CALL(w2c_l4DrawTextButton)((uint32_t)place);
    else
        W2C_CALL(w2c_l4DrawPictureButton)((uint32_t)place);
    if (!l4_word(menu_locked, 0) || !w2c_isEnterButton(l4_word(button, 0), keys))
        return;
    W2C_CALL(w2c_l4Pen)(0);
    rounded_frame(x, y, width, height);
    rounded_frame(x - 1, y - 1, width + 2, height + 2);
}
