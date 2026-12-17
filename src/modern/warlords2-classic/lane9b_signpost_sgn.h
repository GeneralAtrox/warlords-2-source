#ifndef WARLORDS2_CLASSIC_LANE9B_SIGNPOST_SGN_H
#define WARLORDS2_CLASSIC_LANE9B_SIGNPOST_SGN_H

#include <stdint.h>

/* The signposts file CURRENT.SGN (540d, WARLORD2.EXE 1.02): a count word, then 0x68-byte records (x, y, line 1
 * at 4, line 2 at 0x36). work is the caller's own stack buffer of the original, handed over so the original
 * routines can reach it: it is left zero. */

/* 540d:0000: copies the two lines of the signpost at x, y into line1 and line2. With no such record they are
 * empty; when both are empty line 1 is "x, y". work is 0xbc bytes: the path, a record and the count. */
void w2c_readCurrentSignpostLines(int16_t x, int16_t y, uint8_t *line1, uint8_t *line2, uint8_t *work);
/* 540d:0103: copies the scenario's signposts file to CURRENT.SGN. work is the 0x28-byte path. */
void w2c_copyScenarioSignpostsToCurrent(uint8_t *work);

#endif