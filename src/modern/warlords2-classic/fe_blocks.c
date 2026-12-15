#include "fe_blocks.h"

#include <string.h>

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
