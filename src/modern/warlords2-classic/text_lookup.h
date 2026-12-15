#ifndef WARLORDS2_CLASSIC_TEXT_LOOKUP_H
#define WARLORDS2_CLASSIC_TEXT_LOOKUP_H

#include "random.h"
#include "ui_data.h"

/* The original's text lookups (7ecb:052f and its two wrappers). A string
 * comes back in one of eight 80-byte slots used in turn, so up to eight
 * results can be held at once, as the original's ring at ds:0x59a8. */
enum { W2C_TEXT_STRING = 0, W2C_TEXT_FILE = 1, W2C_TEXT_ERROR = 2, W2C_TEXT_SLOTS = 8, W2C_TEXT_SLOT = 80 };

typedef struct {
    const W2cStrings *tables[3];   /* STRING.DAT, FILE.DAT, ERROR.DAT (ds:0x267c) */
    W2cRandom *random;             /* a negative index picks a string at random */
    char ring[W2C_TEXT_SLOTS][W2C_TEXT_SLOT];
    int16_t next;                  /* ds:0x267a */
} W2cText;

/* string_lookup (7ecb:052f): string `index` of `group` in table `table`.
 * A negative index is dice(1, count, -1); an index past the group's last
 * string gives the last. Bytes outside the table read as 0. */
const char *w2c_stringLookup(W2cText *text, int16_t table, int16_t group, int16_t index);
/* get_string (7ecb:04f0): STRING.DAT. */
const char *w2c_getString(W2cText *text, int16_t group, int16_t index);
/* get_file_string (7ecb:0505): FILE.DAT. */
const char *w2c_getFileString(W2cText *text, int16_t group, int16_t index);

#endif
