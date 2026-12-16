#include "lane8_d_ui.h"
#include "lane8_d_calls.h"
#include "lane4_calls.h"
#include "doc_markup.h"
#include <string.h>

#define HELP_FILE 0x312505c6u /* ds:0x5c6, WARLORD2.HLP */
#define NO_HELP 0x312505d8u /* ds:0x5d8, what is printed when it is missing */
#define USER_TITLE 0x312505e6u /* ds:0x5e6, the user button's title */
#define USER_TEXT 0x31255c38u /* ds:0x5c38, what the user button does */

enum { READ_BINARY = 2 };

/* work: one record of the help file (button, kind, two 50-byte lines), the mouse place, how many records. */
enum { RECORD = 0, RECORD_BYTES = 0x68, RECORD_KIND = 2, RECORD_FIRST = 4, RECORD_SECOND = 0x36, MOUSE = 0x68,
    MOUSE_Y = 0x6a, COUNT = 0x6c, COUNT_BYTES = 2, WORK_BYTES = 0x70, TOKEN_BYTES = 0x50 };

/* The original keeps the record on its stack: work is left as it was found. */
void w2c_showButtonContextHelp(int16_t button, uint8_t *busy, uint8_t *work)
{
    if (l4_word(busy, 0))
        return;
    const int16_t file = W2C_CALL(w2c_l4OpenText)(HELP_FILE, READ_BINARY);
    if (file < 0) {
        W2C_CALL(w2c_l8dPrintf)(NO_HELP);
        return;
    }
    int found = 0;
    W2C_CALL(w2c_l8dReadHelp)(file, work + COUNT, COUNT_BYTES);
    /* At least one record is read, whatever the count says. */
    for (int16_t read = 0;;) {
        W2C_CALL(w2c_l8dReadHelp)(file, work + RECORD, RECORD_BYTES);
        if (l4_word(work, RECORD) == button)
            found = 1;
        read++;
        if (l4_word(work, RECORD) == button || read >= l4_word(work, COUNT))
            break;
    }
    W2C_CALL(w2c_l4Close)(file);
    if (found) {
        W2C_CALL(w2c_l4MouseAt)(work + MOUSE);
        const int16_t x = l4_word(work, MOUSE), y = l4_word(work, MOUSE_Y);
        if (l4_word(work, RECORD_KIND) == 0) {
            W2C_CALL(w2c_l8dOpenPopup)(x, y, 0);
            W2C_CALL(w2c_l8dPopupLines)(work + RECORD_FIRST, work + RECORD_SECOND);
            l4_put(busy, 0, 1);
        } else
            W2C_CALL(w2c_l8dControlHelp)(l4_word(work, RECORD_KIND), x, y);
    }
    memset(work, 0, WORK_BYTES);
}

/* The controls by number, and where each army type of a side keeps its five numbers. */
enum { FIRST_TYPE = 1, LAST_TYPE = 4, FIRST_BUY = 5, LAST_BUY = 0x18, FIRST_USER = 0x21, LAST_USER = 0x24,
    FIRST_STACK = 0x25, LAST_STACK = 0x2c, FIRST_ORDER = 0x2d, LAST_ORDER = 0x47, SIDE_TYPES = 0x41,
    TYPE_A = 0, TYPE_B = 4, TYPE_C = 8, TYPE_D = 0xc, TYPE_E = 0x10, OWN_CITY = 1 };

void w2c_showGameControlHelp(int16_t control, int16_t x, int16_t y, const uint8_t *side, const uint8_t *types,
    uint8_t *busy)
{
    if (control >= FIRST_TYPE && control <= LAST_TYPE) {
        const int8_t *type = (const int8_t *)types + l4_word(side, 0) * SIDE_TYPES + control;
        if (type[TYPE_A] < 0)
            return;
        W2C_CALL(w2c_l8dTypePopup)(type[TYPE_A], type[TYPE_B], type[TYPE_C], type[TYPE_E], type[TYPE_D], x, y);
    } else if (control >= FIRST_BUY && control <= LAST_BUY)
        W2C_CALL(w2c_l8dBuyable)(OWN_CITY, control - FIRST_BUY);
    else if (control >= FIRST_USER && control <= LAST_USER) {
        W2C_CALL(w2c_l8dUserTitle)(control - FIRST_USER);
        W2C_CALL(w2c_l8dOpenPopup)(x, y, 0);
        W2C_CALL(w2c_l8dPopupLinesAt)(USER_TITLE, USER_TEXT);
    } else if (control >= FIRST_STACK && control <= LAST_STACK)
        W2C_CALL(w2c_l8dStackSlot)(control - FIRST_STACK, x, y);
    else if (control >= FIRST_ORDER && control <= LAST_ORDER)
        W2C_CALL(w2c_l8dOrderSlot)(control - FIRST_ORDER, x, y);
    else
        return;
    l4_put(busy, 0, 1);
}

/* The marks of a formatted text: '#' and a letter, then what that letter reads. work holds a text read. */
enum { MARK = '#', ORIGIN_Y = 0, ORIGIN_X = 2, SMALL_FONT = 1, TEXT_FONT = 2, WHITE = 0xf, PAPER = 0, EDGE = 3 };

void w2c_drawFormattedHelpFile(uint32_t path, int16_t x, int16_t y, uint8_t *origin, uint8_t *text, uint8_t *work)
{
    l4_put(origin, ORIGIN_X, x);
    l4_put(origin, ORIGIN_Y, y);
    const int16_t file = W2C_CALL(w2c_l4OpenText)(path, READ_BINARY);
    if (file < 0)
        return;
    const int16_t size = (int16_t)W2C_CALL(w2c_l4FileLength)(file);
    const uint32_t memory = W2C_CALL(w2c_l4TextMemory)(size);
    /* text is what the file holds, at that address. */
    W2C_CALL(w2c_l4ReadTable)(file, memory, size);
    W2C_CALL(w2c_l4MouseHide)();
    uint8_t *at = text, point[4], rect[8], value[2];
    for (int done = 0; !done;) {
        while (*at != MARK)
            at++;
        const int letter = (int8_t)at[1];
        at += 2;
        switch (letter) {
        case 'C': /* a text centred on a place */
        case 'L': /* a text from a place on */
        case 'R': /* a text that ends at a place */
            w2c_parseInlinePointCoords(point, &at, origin);
            w2c_parseInlineStringToken(work, &at);
            if (letter == 'C')
                W2C_CALL(w2c_l4TextCentredOwn)(l4_word(point, 0), l4_word(point, 2), work);
            else if (letter == 'L')
                W2C_CALL(w2c_l4TextAtOwn)(l4_word(point, 0), l4_word(point, 2), work);
            else
                W2C_CALL(w2c_l4TextRightOwn)(l4_word(point, 0), l4_word(point, 2), work);
            break;
        case 'E': /* the end of the page */
            done = 1;
            break;
        case 'F': /* the text font in a colour of three digits */
            w2c_parseInlineDecimalInt(value, &at);
            W2C_CALL(w2c_l4Font)(TEXT_FONT, l4_word(value, 0), PAPER, EDGE);
            break;
        case 'G': /* part of a picture: its rectangle, the picture, where it goes */
            w2c_parseInlineRectCoords(rect, &at);
            w2c_parseInlineDecimalInt(value, &at);
            w2c_parseInlinePointCoords(point, &at, origin);
            W2C_CALL(w2c_l4Sprite)(l4_word(value, 0), l4_word(rect, 0), l4_word(rect, 2), l4_word(rect, 4),
                l4_word(rect, 6), l4_word(point, 0), l4_word(point, 2));
            break;
        case 'H':
            W2C_CALL(w2c_l4Font)(SMALL_FONT, WHITE, PAPER, EDGE);
            break;
        case 'T':
            W2C_CALL(w2c_l4Font)(TEXT_FONT, WHITE, PAPER, EDGE);
            break;
        default:
            break;
        }
    }
    W2C_CALL(w2c_l4FreeText)(memory);
    W2C_CALL(w2c_l4Close)(file);
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, TOKEN_BYTES); /* the original's token is on its stack */
}
