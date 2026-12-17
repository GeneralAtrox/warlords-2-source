#ifndef WARLORDS2_DELUXE_DLANE23_F_H
#define WARLORDS2_DELUXE_DLANE23_F_H

#include <stdint.h>

#include "dlane23_f_calls.h"

/* Lane 23 group f (research/check-specs-deluxe-lane23f.tsv): the statistics report dialog of Deluxe 2.2.4,
   segment a619. Its five pages (armies, cities, gold, new units, winning) draw one bar per side. Each routine
   takes the original's globals as blocks in the original byte layout; the original callees are bound through
   dlane23_f_calls.c.
   report: ds:0x2744..0x2783 (page +0, text places +2..+0xd, bar rows +0xe, bar pictures +0x1e, scale +0x3e).
   sides:  ds:0x9890..0x98a7 (eight hidden flags +0, eight values +8).
   game:   the game-state segment 3ba8. */

#define L23F_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L23F_DATA(offset) L23F_FAR(0x4573, offset)

enum { L23F_PAGE = 0, L23F_TEXT = 2, L23F_ROWS = 0xe, L23F_PICTURES = 0x1e, L23F_SCALE = 0x3e };
enum { L23F_HIDDEN = 0, L23F_VALUES = 8, L23F_SIDES = 8 };
enum { L23F_ARMIES = 0, L23F_CITIES = 1, L23F_GOLD = 2, L23F_UNITS = 3, L23F_WINNING = 4 };
enum { L23F_VIEW = 0x16, L23F_TOP_VIEW = 0x18 };

static __inline int16_t l23f_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l23f_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* dlane23_f_dialog.c */
void w2d_showStatsReportPage(int16_t page, int16_t *current, int16_t *flag);
void w2d_openStatsReport(int16_t open, const int16_t *dialogs, const int16_t *page, const int16_t *strings,
    int16_t *flag, uint8_t *text, uint32_t textFar);
void w2d_statsReportPageButton(int16_t page);
void w2d_closeStatsReport(int16_t *flag);
void w2d_statsReportLegal(const int16_t *page);
int16_t w2d_statsReportEvent(const int16_t *event);
void w2d_statsReportCursor(void);
void w2d_statsReportPrePost(int16_t phase);
void w2d_statsReportDraw(void);
void w2d_notifyStatsReportGold(const int16_t *page);
void w2d_notifyStatsReportCity(const int16_t *page);

/* dlane23_f_values.c */
int16_t w2d_countStatsReport(uint8_t *report, uint8_t *sides, const uint8_t *game, const uint8_t *armies,
    const int16_t *values, const int16_t *viewer);
void w2d_winningScores(int16_t *scores, uint8_t *report, const uint8_t *sides);
void w2d_drawStatsReportBars(const uint8_t *report, uint8_t *sides, uint8_t *text, const uint8_t *zero);

#endif
