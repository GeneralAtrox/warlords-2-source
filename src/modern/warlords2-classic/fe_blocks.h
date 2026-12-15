#ifndef WARLORDS2_CLASSIC_FE_BLOCKS_H
#define WARLORDS2_CLASSIC_FE_BLOCKS_H
#include <stdint.h>

#include "random.h"

/* Front-end functions in block form for tools/check_function.py: each takes
 * the original's globals as blocks with the original byte layout and calls
 * the live function WAR2.exe uses. Compiled into the comparison library only. */

/* The three tables are the locked STRING, FILE and ERROR handles; next is
 * ds:0x267a and ring the 640 bytes at ds:0x59a8. Returns the near offset the
 * original returns in AX. */
int16_t w2c_stringLookupBlock(W2cRandom *r, int16_t table, int16_t group, int16_t index, uint8_t *next,
                              uint8_t *ring, const uint8_t *strings, const uint8_t *files, const uint8_t *errors);
int16_t w2c_getStringBlock(W2cRandom *r, int16_t group, int16_t index, uint8_t *next, uint8_t *ring,
                           const uint8_t *strings);
int16_t w2c_getFileStringBlock(W2cRandom *r, int16_t group, int16_t index, uint8_t *next, uint8_t *ring,
                               const uint8_t *files);

/* 7ae8:0341: height and end_x are the words at ds:0x4c50 and 0x4c52; rect
 * the caller's 8 bytes. */
void w2c_menuAreaRectBlock(const uint8_t *height, const uint8_t *end_x, uint8_t *rect);

/* 89e0:0567: selected is the far pointer at ds:0x5e62, count ds:0x30f6,
 * included the eight words at ds:0x6842. */
int16_t w2c_stackAllSelectedBlock(const uint8_t *selected, const uint8_t *count, const uint8_t *included);

#endif
