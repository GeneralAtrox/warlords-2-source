#include "ui_button_ops.h"
#include "lane4_calls.h"

enum { DOUBLE_CLICK = 40, RIGHT_PRESS = 3 };

/* The place of a button in the table, or -1. */
static int find_button(const uint8_t *count, const uint8_t *buttons, int16_t button)
{
    for (int i = 0; i < l4_word(count, 0); i++)
        if (l4_word(buttons, i * UI_BUTTON_BYTES) == button)
            return i;
    return -1;
}

int16_t w2c_isDoubleClickInterval(int32_t first, int32_t second)
{
    return second - first < DOUBLE_CLICK;
}

void w2c_setUiIdleCallback(int32_t routine, uint8_t *idle)
{
    l4_putLong(idle, 0, (uint32_t)routine);
}

void w2c_defaultUiIdleCallback(void)
{
}

void w2c_redrawMenuBarLocked(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawMenuBar)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_resetUiLooks(const uint8_t *count, uint8_t *buttons, const uint8_t *area_count, uint8_t *areas)
{
    for (int i = 0; i < l4_word(count, 0); i++)
        buttons[i * UI_BUTTON_BYTES + UI_LOOK] = buttons[i * UI_BUTTON_BYTES + UI_DRAWN] = 0;
    for (int i = 0; i < l4_word(area_count, 0); i++)
        l4_put(areas, i * UI_AREA_BYTES + UI_AREA_ON, 0);
}

int16_t w2c_uiButtonIndex(int16_t button, const uint8_t *count, const uint8_t *buttons)
{
    for (int at = 0; at < l4_word(count, 0); at++)
        if (l4_word(buttons, at * UI_BUTTON_BYTES) == button)
            return (int16_t)at;
    return 0;
}

void w2c_setButtonSpriteIndex(int16_t button, int16_t sprite, const uint8_t *count, uint8_t *buttons)
{
    const int at = find_button(count, buttons, button);
    uint8_t *row = buttons + at * UI_BUTTON_BYTES;
    if (at < 0 || l4_word(row, UI_SPRITE) == sprite)
        return;
    l4_put(row, UI_SPRITE, sprite);
    row[UI_DRAWN] = 0;
}

void w2c_setUiButtonCaption(int16_t button, int32_t caption, const uint8_t *count, uint8_t *buttons)
{
    const int at = find_button(count, buttons, button);
    uint8_t *row = buttons + at * UI_BUTTON_BYTES;
    if (at < 0 || l4_long(row, UI_CAPTION) == (uint32_t)caption)
        return;
    l4_putLong(row, UI_CAPTION, (uint32_t)caption);
    row[UI_DRAWN] = 0;
}

int16_t w2c_uiButtonSprite(int16_t button, const uint8_t *count, const uint8_t *buttons)
{
    const int at = find_button(count, buttons, button);
    return (int16_t)(at < 0 ? 0 : l4_word(buttons, at * UI_BUTTON_BYTES + UI_SPRITE));
}

void w2c_setUiButtonLookNoDraw(int16_t button, int16_t look, const uint8_t *count, uint8_t *buttons)
{
    const int at = find_button(count, buttons, button);
    if (at < 0)
        return;
    buttons[at * UI_BUTTON_BYTES + UI_LOOK] = (uint8_t)look;
    buttons[at * UI_BUTTON_BYTES + UI_DRAWN] = 1;
}

int16_t w2c_uiButtonLook(int16_t button, const uint8_t *count, const uint8_t *buttons)
{
    const int at = find_button(count, buttons, button);
    return (int16_t)(at < 0 ? 0 : buttons[at * UI_BUTTON_BYTES + UI_LOOK]);
}

void w2c_drawUiButtonById(int16_t button, const uint8_t *tables, const uint8_t *count, const uint8_t *buttons)
{
    const int at = find_button(count, buttons, button);
    if (at >= 0)
        W2C_CALL(w2c_l4DrawButton)(l4_long(tables, 0) + (uint32_t)(at * UI_BUTTON_BYTES));
}

void w2c_uiDisableArea(int16_t area, const uint8_t *area_count, uint8_t *areas)
{
    for (int i = l4_word(area_count, 0) - 1; i >= 0; i--)
        if (l4_word(areas, i * UI_AREA_BYTES) == area) {
            l4_put(areas, i * UI_AREA_BYTES + UI_AREA_ON, 0);
            return;
        }
}

void w2c_handleUiMousePress(const uint8_t *event, const uint8_t *buttons, const uint8_t *held, const uint8_t *busy,
    uint8_t *pressed)
{
    const int16_t at = W2C_CALL(w2c_l4ButtonAt)();
    if (!at)
        return;
    if (l4_word(event, 0) == RIGHT_PRESS) {
        if (!l4_word(held, 0))
            W2C_CALL(w2c_l4ContextHelp)(l4_word(buttons, at * UI_BUTTON_BYTES));
        return;
    }
    if (l4_word(busy, 0) || l4_word(busy, 2) || l4_word(busy, 4))
        return;
    l4_put(pressed, 2, at);
    W2C_CALL(w2c_l4PressAt)(l4_word(event, 0));
}

void w2c_updateMousePointer(void)
{
    W2C_CALL(w2c_l4SetPointer)(W2C_CALL(w2c_l4PointerShape)());
}
