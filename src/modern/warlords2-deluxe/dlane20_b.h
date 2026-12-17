#ifndef WARLORDS2_DELUXE_DLANE20_B_H
#define WARLORDS2_DELUXE_DLANE20_B_H

#include <stdint.h>

#include "dlane20_b_calls.h"

/* Lane 20 group b (research/check-specs-deluxe-lane20b.tsv): the new units report of overlay segment 9eb8 and the
   ruin result dialog of overlay segment ab28 of Deluxe 2.2.4. Each routine takes the original's globals as blocks
   in the original byte layout; the original callees are bound through dlane20_b_calls.c.

   report is ds:0x94f0 (eight 100-byte arrays and the count byte at +800), pointer the far pointer ds:0x9811 to it,
   state the game-state segment 3ba8, armies the army bank 2dc1:8880, selection the selected army ds:0x8048 and the
   selected group ds:0x804c (two far pointers), event a dialog event (word 0 its type, word 1 its message). */

/* dlane20_b_report.c */
void w2d_clearNewUnitsReport(uint8_t *report);
void w2d_pointNewUnitsReport(uint8_t *pointer);
void w2d_releaseNewUnitsReport(void);
int16_t w2d_newUnitsReportCount(const uint8_t *report);
void w2d_openNewUnitsReportList(const uint8_t *report, int16_t *rows, int16_t *first, int16_t *last,
                                int16_t *scrolls);
void w2d_drawNewUnitsReportRows(const uint8_t *report, const int16_t *rows,
                                const int16_t *first, const int16_t *side, uint8_t *text, uint32_t text_far);
void w2d_scrollNewUnitsReport(int16_t position, int16_t *first, int16_t *last, int16_t *scrolls);

/* dlane20_b_ruin.c */
void w2d_openRuinResultDialog(int16_t *line);
void w2d_drawRuinResultLine(uint16_t offset, uint16_t segment, int16_t *line, const int16_t *places);
void w2d_setRuinResultButtons(int16_t found, int16_t *choice);
void w2d_ruinResultTakeItems(uint8_t *state, const uint8_t *armies, uint8_t *selection, const int16_t *found_count,
                             const int16_t *found, int16_t *count);
void w2d_ruinResultLeave(const int16_t *where, uint8_t *selection, int16_t *count);
void w2d_ruinResultLegal(void);
int16_t w2d_ruinResultEvent(const int16_t *event, const int16_t *choice);
void w2d_ruinResultCursor(void);
void w2d_ruinResultPrePost(int16_t phase);
void w2d_ruinResultDraw(void);

#endif
