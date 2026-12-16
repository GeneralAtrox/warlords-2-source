#ifndef WARLORDS2_CLASSIC_DOC_MARKUP_H
#define WARLORDS2_CLASSIC_DOC_MARKUP_H

#include <stdint.h>

/* Text tables and the marks inside formatted texts (7ecb, WARLORD2.EXE 1.02) in block form.
 * at is the place in the text, moved past what is read. */

/* 7ecb:0356: Seeds the dice with the time. */
void w2c_seedRandomFromClock(void);
/* 7ecb:03a0: Reads the game's, the errors' and the file names' texts; stops at the first file that is missing. */
void w2c_loadStringTables(const uint8_t *names, uint8_t *handles);
/* 7ecb:051a: A text of the error table. */
uint32_t w2c_errorString(int16_t group, int16_t text);
/* 7ecb:08e9: Reads a number of three digits. */
void w2c_parseInlineDecimalInt(uint8_t *value, uint8_t **at);
/* 7ecb:0924: Reads four numbers, each after a separator. */
void w2c_parseInlineRectCoords(uint8_t *rect, uint8_t **at);
/* 7ecb:0995: Reads a place and moves it to the page's corner. */
void w2c_parseInlinePointCoords(uint8_t *point, uint8_t **at, const uint8_t *origin);
/* 7ecb:09e0: Reads a text up to the next bar. */
void w2c_parseInlineStringToken(uint8_t *token, uint8_t **at);
/* 7ecb:062a: The number of pages a formatted text says it has (#nD and three digits), read up to its end (#nE). */
int16_t w2c_countFormattedTextPages(uint32_t path, const uint8_t *text);
/* 7ecb:0a16: Does nothing. */
void w2c_noopTextHook(void);

#endif
