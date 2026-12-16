#include "dialog_stock_ops.h"
#include "lane4_calls.h"
#include <string.h>

enum { NO_DIALOG_Y = 400, HIGH_STYLE = 2, HIGH_TITLE_Y = 0x50, TITLE_Y = 0x20 };
enum { PROMPT_SCREEN = 5, PROMPT_DEFAULT_WIDTH = 0xe8, KIND_PROMPT = 0, KIND_MESSAGE = 1 };
/* The prompt's places in the table from ds:0x2318 on. */
enum { LINE_BYTES = 16, TITLE_AT = 0x50, BOX_AT = 0x54 };

int16_t w2c_openDialogDepth(const uint8_t *depth)
{
    return l4_word(depth, 0);
}

int16_t w2c_topDialogTitleY(const uint8_t *depth, const uint8_t *open)
{
    const int top = l4_word(depth, 0) - 1;
    if (top < 0)
        return NO_DIALOG_Y;
    return l4_word(open, top * 2) == HIGH_STYLE ? HIGH_TITLE_Y : TITLE_Y;
}

void w2c_topDialogOrigin(uint8_t *x, uint8_t *y, const uint8_t *depth, const uint8_t *open, const uint8_t *places)
{
    const int top = l4_word(depth, 0) - 1;
    l4_put(x, 0, top < 0 ? 0 : l4_word(places, l4_word(open, top * 2) * 4));
    l4_put(y, 0, top < 0 ? 0 : l4_word(places, l4_word(open, top * 2) * 4 + 2));
}

int16_t w2c_topDialogStyle(const uint8_t *depth, const uint8_t *open)
{
    const int top = l4_word(depth, 0) - 1;
    return (int16_t)(top < 0 ? -1 : l4_word(open, top * 2));
}

static void close_list(uint8_t *menu_locked, int16_t row)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4MouseShow)();
    l4_put(menu_locked, 0, 0);
    W2C_CALL(w2c_l4ListChosen)(row);
}

void w2c_confirmListPickerSelection(uint8_t *menu_locked, const uint8_t *chosen, const uint8_t *rows)
{
    close_list(menu_locked, l4_word(rows, l4_word(chosen, 0) * 2));
}

void w2c_cancelListPickerSelection(uint8_t *menu_locked)
{
    close_list(menu_locked, -1);
}

void w2c_openTextPromptBox(uint32_t title, uint32_t first, uint32_t second, const uint8_t *text, int32_t ok,
    int32_t cancel, int16_t id, int16_t limit, int16_t width, uint8_t *menu_locked, uint8_t *prompt)
{
    l4_put(menu_locked, 0, 1);
    l4_put(prompt, PROMPT_KIND, KIND_PROMPT);
    l4_put(prompt, PROMPT_ID, id);
    l4_put(prompt, PROMPT_LIMIT, limit);
    l4_put(prompt, PROMPT_WIDTH, width > 0 ? width : PROMPT_DEFAULT_WIDTH);
    l4_putLong(prompt, PROMPT_OK, (uint32_t)ok);
    l4_putLong(prompt, PROMPT_CANCEL, (uint32_t)cancel);
    strcpy((char *)prompt + PROMPT_TEXT, (const char *)text);
    l4_put(prompt, PROMPT_LENGTH, (int)strlen((const char *)text));
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawPrompt)(title, first, second);
    W2C_CALL(w2c_l4UseScreen)(PROMPT_SCREEN);
    W2C_CALL(w2c_l4MessageLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_drawTextPromptBox(uint32_t title, uint32_t first, uint32_t second, const uint8_t *layout, const uint8_t *text)
{
    /* The places for the lines depend on how many there are. */
    const uint8_t *lines = layout + (2 + (first != 0) + (second != 0)) * LINE_BYTES;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(1);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, TITLE_AT), l4_word(layout, TITLE_AT + 2), title);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    if (first)
        W2C_CALL(w2c_l4TextCentred)(l4_word(lines, 0), l4_word(lines, 2), first);
    if (second)
        W2C_CALL(w2c_l4TextCentred)(l4_word(lines, 4), l4_word(lines, 6), second);
    W2C_CALL(w2c_l4TextBox)(l4_word(layout, BOX_AT), l4_word(layout, BOX_AT + 2), l4_word(layout, BOX_AT + 4),
        l4_word(layout, BOX_AT + 6), text);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_completeMessageBoxChoice(int16_t yes, const uint8_t *kind)
{
    W2C_CALL(w2c_l4DialogClose)();
    if (l4_word(kind, 0) == KIND_PROMPT) {
        if (yes)
            W2C_CALL(w2c_l4InvokePromptYes)();
        else
            W2C_CALL(w2c_l4InvokePromptNo)();
    } else if (l4_word(kind, 0) == KIND_MESSAGE) {
        if (yes)
            W2C_CALL(w2c_l4InvokeMessageYes)();
        else
            W2C_CALL(w2c_l4InvokeMessageNo)();
    }
}

void w2c_invokeMessageBoxOk(void)
{
    W2C_CALL(w2c_l4MessageYes)();
}

void w2c_invokeMessageBoxCancel(void)
{
    W2C_CALL(w2c_l4MessageNo)();
}

void w2c_invokeTextPromptOk(const uint8_t *text)
{
    W2C_CALL(w2c_l4PromptYes)(text);
}

void w2c_invokeTextPromptCancel(void)
{
    W2C_CALL(w2c_l4PromptNo)();
}

void w2c_noopStartupHook(void)
{
}
