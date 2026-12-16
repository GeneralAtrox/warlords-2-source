#include "lane8_e_debug_text.h"
#include "lane8_e_calls.h"
#include "lane4_calls.h"
#include "hero_rules.h"
#include <string.h>

enum { WHITE = 15, GREY = 7, ROW_OF_EIGHT = 8, VALUE_DIGITS = 3, MOST_SHOWN = 999, TITLE_WIDTH = 45 };
enum { MESSAGE_LINES = 5, FIRST_FOR_ALL = 3, NO_MOUSE_LINE = 4 };
enum { EDIT_BYTES = 51 };
enum {
    KEY_BACKSPACE = 8, KEY_TAB = 9, KEY_ENTER = 0xd, KEY_ESCAPE = 0x1b, FIRST_TYPED = 0x14, KEY_0x10F = 0x10f,
    KEY_HOME = 0x147, KEY_UP = 0x148, KEY_LEFT = 0x14b, KEY_RIGHT = 0x14d, KEY_END = 0x14f, KEY_DOWN = 0x150,
    KEY_DELETE = 0x153
};

static int16_t word_at(const uint8_t *p, int index)
{
    return (int16_t)(p[2 * index] | p[2 * index + 1] << 8);
}

void w2c_drawAiDebugValueRow(int16_t x, int16_t y, const uint8_t *text, const uint8_t *values, int16_t count,
    int16_t add, const uint8_t *colors, const uint8_t *blank)
{
    W2C_CALL(w2c_l8eDrawPaddedRomText)(x, y, text, WHITE, 0, TITLE_WIDTH);
    for (int16_t i = 0; i < count; i++) {
        int16_t color = count == ROW_OF_EIGHT ? word_at(colors, i) : WHITE;
        int16_t value = (int16_t)(word_at(values, i) + add);
        int16_t column = (int16_t)(x + i * 4 + 10);
        if (value != 0 && value != -1)
            W2C_CALL(w2c_l8eDrawRomNumber)(column, y, value > 1000 ? MOST_SHOWN : value, VALUE_DIGITS, color, 0);
        else
            W2C_CALL(w2c_l8eDrawRomText)(column, y, blank, color, 0);
    }
}

static void draw_message(const uint8_t *text, int16_t kind, int16_t color, const uint8_t *places)
{
    if (kind != NO_MOUSE_LINE)
        W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l8eDrawPaddedRomText)(word_at(places, kind), word_at(places, MESSAGE_LINES + kind), text, color,
        0, word_at(places, 2 * MESSAGE_LINES + kind));
    if (kind != NO_MOUSE_LINE)
        W2C_CALL(w2c_l4MouseShow)();
}

void w2c_showDebugMessage(const uint8_t *text, int16_t kind, int16_t wait, const uint8_t *side,
    const uint8_t *types, const uint8_t *places)
{
    if (kind < FIRST_FOR_ALL && word_at(types, word_at(side, 0)) != 0)
        return;
    draw_message(text, kind, wait ? WHITE : GREY, places);
    if (wait) {
        W2C_CALL(w2c_waitForKeyL2b)();
        draw_message(text, kind, GREY, places);
    }
}

/* The cell under the cursor, lit when blink is set. */
static void draw_cell(const uint8_t *line, int16_t x, int16_t y, int16_t at, int16_t color, int16_t blink)
{
    W2C_CALL(w2c_l8eDrawRomGlyph)((int16_t)(x + at), y, line[at], color, blink);
}

int16_t w2c_editRomTextLine(uint8_t *text, int16_t x, int16_t y, int16_t length, int16_t color, uint8_t *line)
{
    uint16_t last = (uint16_t)(length - 1), at = 0;
    int16_t key;
    uint8_t blink = 0;
    memset(line, 0, EDIT_BYTES);
    strcpy((char *)line, (const char *)text);
    W2C_CALL(w2c_l8eDrawPaddedRomText)(x, y, line, color, 0, length);
    for (;;) {
        blink ^= 1;
        draw_cell(line, x, y, (int16_t)at, color, blink);
        key = W2C_CALL(w2c_l8eReadKey)(0);
        draw_cell(line, x, y, (int16_t)at, color, 0);
        if (key == KEY_ESCAPE || key == KEY_UP || key == KEY_TAB || key == KEY_DOWN || key == KEY_0x10F)
            break;
        if (key == KEY_ENTER) {
            if (at != 0 && at != last)
                memset(line + at, 0, (size_t)((uint16_t)length - at));
            memcpy(text, line, (uint16_t)length);
            break;
        }
        if (key == KEY_RIGHT)
            key = line[at];
        if (key == KEY_END) {
            for (uint16_t i = (uint16_t)length; i-- != 0;)
                if (line[i] != 0) {
                    blink = 0;
                    at = i == last ? i : (uint16_t)(i + 1);
                    break;
                }
        } else if (key == KEY_DELETE) {
            for (uint16_t i = at; i < (uint16_t)length; i++) {
                line[i] = line[i + 1];
                draw_cell(line, x, y, (int16_t)i, color, 0);
            }
        } else if (key == KEY_HOME) {
            blink = 0;
            at = 0;
        } else if (key == KEY_LEFT || key == KEY_BACKSPACE) {
            blink = 0;
            if (at != 0)
                at--;
        } else if ((uint16_t)key >= FIRST_TYPED) {
            blink = 0;
            line[at] = (uint8_t)key;
            draw_cell(line, x, y, (int16_t)at, color, 0);
            if (at != last)
                at++;
        }
    }
    for (uint16_t i = 0; i < (uint16_t)length; i++)
        W2C_CALL(w2c_l8eDrawRomGlyph)((int16_t)(x + i), y, (int8_t)text[i], color, 0);
    memset(line, 0, EDIT_BYTES);
    return key;
}
