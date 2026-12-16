#include "doc_markup.h"
#include "lane4_calls.h"
#include <string.h>

enum { READ_BINARY = 2, STRING_TABLES = 3, ERROR_TABLE = 2, FIRST_TABLE_TAG = 0xa6 };
enum { MARK = '#', MARK_PAGES = 'D', MARK_END = 'E', TOKEN_END = '|' };

void w2c_seedRandomFromClock(void)
{
    uint8_t now[4];
    W2C_CALL(w2c_l4Seed)((int16_t)W2C_CALL(w2c_l4Clock)(now));
}

void w2c_loadStringTables(const uint8_t *names, uint8_t *handles)
{
    /* The handles lie in the order errors, file names, texts. */
    static const uint8_t place[STRING_TABLES] = { 8, 0, 4 };
    for (int i = 0; i < STRING_TABLES; i++) {
        const int16_t file = W2C_CALL(w2c_l4OpenTable)(names, READ_BINARY);
        if (file < 0)
            return;
        const int16_t size = (int16_t)W2C_CALL(w2c_l4TableLength)(file);
        const uint32_t handle = W2C_CALL(w2c_l4MemAlloc)((uint32_t)(int32_t)size, 0, (int16_t)(FIRST_TABLE_TAG + i), 0);
        l4_putLong(handles, place[i], handle);
        W2C_CALL(w2c_l4ReadTable)(file, W2C_CALL(w2c_l4LockPlane)(handle), size);
        W2C_CALL(w2c_l4MemUnlock)(handle);
        W2C_CALL(w2c_l4Close)(file);
        names += strlen((const char *)names) + 1;
    }
}

uint32_t w2c_errorString(int16_t group, int16_t text)
{
    return W2C_CALL(w2c_l4Lookup)(ERROR_TABLE, group, text);
}

void w2c_parseInlineDecimalInt(uint8_t *value, uint8_t **at)
{
    const uint8_t *digits = *at;
    l4_put(value, 0, (digits[0] - '0') * 100 + (digits[1] - '0') * 10 + digits[2] - '0');
    *at += 3;
}

static void parse_numbers(uint8_t *values, uint8_t **at, int count)
{
    for (int i = 0; i < count; i++) {
        ++*at;
        w2c_parseInlineDecimalInt(values + i * 2, at);
    }
    ++*at;
}

void w2c_parseInlineRectCoords(uint8_t *rect, uint8_t **at)
{
    parse_numbers(rect, at, 4);
}

void w2c_parseInlinePointCoords(uint8_t *point, uint8_t **at, const uint8_t *origin)
{
    parse_numbers(point, at, 2);
    l4_put(point, 0, l4_word(point, 0) + l4_word(origin, 2));
    l4_put(point, 2, l4_word(point, 2) + l4_word(origin, 0));
}

void w2c_parseInlineStringToken(uint8_t *token, uint8_t **at)
{
    while (*++*at != TOKEN_END)
        *token++ = **at;
    *token = 0;
}

int16_t w2c_countFormattedTextPages(uint32_t path, const uint8_t *text)
{
    uint8_t pages[2] = { 0, 0 };
    const int16_t file = W2C_CALL(w2c_l4OpenText)(path, READ_BINARY);
    if (file < 0)
        return 0;
    const int16_t size = (int16_t)W2C_CALL(w2c_l4FileLength)(file);
    const uint32_t memory = W2C_CALL(w2c_l4TextMemory)(size);
    /* text is what the file holds, at that address. */
    W2C_CALL(w2c_l4ReadTable)(file, memory, size);
    for (int c = 0; c != MARK_PAGES && c != MARK_END; text++)
        if (*text == MARK) {
            c = *++text;
            if (c == MARK_PAGES)
                l4_put(pages, 0, (text[1] - '0') * 100 + (text[2] - '0') * 10 + text[3] - '0');
        }
    W2C_CALL(w2c_l4FreeText)(memory);
    W2C_CALL(w2c_l4Close)(file);
    return l4_word(pages, 0);
}

void w2c_noopTextHook(void)
{
}
