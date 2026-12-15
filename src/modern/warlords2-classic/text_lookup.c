#include "text_lookup.h"

static uint16_t word_at(const W2cStrings *table, uint16_t at)
{
    if (!table || !table->data || (size_t)at + 1 >= table->size) return 0;
    return (uint16_t)(table->data[at] | table->data[at + 1] << 8);
}

const char *w2c_stringLookup(W2cText *text, int16_t table, int16_t group, int16_t index)
{
    int16_t slot = text->next;
    char *out = text->ring[slot & (W2C_TEXT_SLOTS - 1)];
    const W2cStrings *strings = table >= 0 && table < 3 ? text->tables[table] : NULL;
    uint16_t first = word_at(strings, (uint16_t)(group * 4));
    int16_t count = (int16_t)word_at(strings, (uint16_t)(group * 4 + 2));
    if (index < 0) index = text->random ? w2c_dice(text->random, 1, count, -1) : 0;
    if (count - 1 < index) index = (int16_t)(count - 1);
    uint16_t at = word_at(strings, (uint16_t)(first + 2 * index));
    int n = 0;
    while (n < W2C_TEXT_SLOT - 1 && strings && strings->data && (size_t)at + n < strings->size &&
           strings->data[at + n]) {
        out[n] = (char)strings->data[at + n];
        ++n;
    }
    out[n] = 0;
    text->next = (int16_t)((slot + 1) % W2C_TEXT_SLOTS);
    return out;
}

const char *w2c_getString(W2cText *text, int16_t group, int16_t index)
{
    return w2c_stringLookup(text, W2C_TEXT_STRING, group, index);
}

const char *w2c_getFileString(W2cText *text, int16_t group, int16_t index)
{
    return w2c_stringLookup(text, W2C_TEXT_FILE, group, index);
}
