#include "fe_blocks.h"

#include <string.h>

#include "fe_logic.h"
#include "game_logic.h"
#include "text_lookup.h"

enum { RING = 0x59a8, WHOLE_SEGMENT = 0x10000 };

/* The handle blocks carry no size: a whole segment, as the original reads. */
static void open_text(W2cText *text, W2cStrings tables[3], W2cRandom *r, const uint8_t *next, const uint8_t *ring,
                      const uint8_t *strings, const uint8_t *files, const uint8_t *errors)
{
    const uint8_t *data[3] = {strings, files, errors};
    memset(text, 0, sizeof(*text));
    for (int i = 0; i < 3; ++i) {
        tables[i].data = (uint8_t *)data[i];
        tables[i].size = data[i] ? WHOLE_SEGMENT : 0;
        text->tables[i] = &tables[i];
    }
    text->random = r;
    memcpy(text->ring, ring, sizeof(text->ring));
    text->next = (int16_t)(next[0] | next[1] << 8);
}

static int16_t close_text(const W2cText *text, const char *result, uint8_t *next, uint8_t *ring)
{
    memcpy(ring, text->ring, sizeof(text->ring));
    next[0] = (uint8_t)text->next;
    next[1] = (uint8_t)((uint16_t)text->next >> 8);
    return (int16_t)(RING + (result - text->ring[0]));
}

int16_t w2c_stringLookupBlock(W2cRandom *r, int16_t table, int16_t group, int16_t index, uint8_t *next,
                              uint8_t *ring, const uint8_t *strings, const uint8_t *files, const uint8_t *errors)
{
    W2cText text;
    W2cStrings tables[3];
    open_text(&text, tables, r, next, ring, strings, files, errors);
    return close_text(&text, w2c_stringLookup(&text, table, group, index), next, ring);
}

int16_t w2c_getStringBlock(W2cRandom *r, int16_t group, int16_t index, uint8_t *next, uint8_t *ring,
                           const uint8_t *strings)
{
    W2cText text;
    W2cStrings tables[3];
    open_text(&text, tables, r, next, ring, strings, NULL, NULL);
    return close_text(&text, w2c_getString(&text, group, index), next, ring);
}

int16_t w2c_getFileStringBlock(W2cRandom *r, int16_t group, int16_t index, uint8_t *next, uint8_t *ring,
                               const uint8_t *files)
{
    W2cText text;
    W2cStrings tables[3];
    open_text(&text, tables, r, next, ring, NULL, files, NULL);
    return close_text(&text, w2c_getFileString(&text, group, index), next, ring);
}

static int16_t word_of(const uint8_t *p)
{
    return (int16_t)(p[0] | p[1] << 8);
}

static void put_word(uint8_t *p, int16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)((uint16_t)v >> 8);
}

void w2c_menuAreaRectBlock(const uint8_t *height, const uint8_t *end_x, uint8_t *rect)
{
    int16_t r[4];
    w2c_menuAreaRect(word_of(end_x), word_of(height), r);
    for (int k = 0; k < 4; ++k) put_word(rect + 2 * k, r[k]);
}

int16_t w2c_stackAllSelectedBlock(const uint8_t *selected, const uint8_t *count, const uint8_t *included)
{
    int16_t flags[8];
    for (int i = 0; i < 8; ++i) flags[i] = (int16_t)(included[2 * i] | included[2 * i + 1] << 8);
    return w2c_stackAllSelected(selected[0] | selected[1] | selected[2] | selected[3],
                                (int16_t)(count[0] | count[1] << 8), flags);
}
