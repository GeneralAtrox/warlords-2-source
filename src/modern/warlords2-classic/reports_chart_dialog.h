#ifndef WARLORDS2_CLASSIC_REPORTS_CHART_DIALOG_H
#define WARLORDS2_CLASSIC_REPORTS_CHART_DIALOG_H

#include <stdint.h>

/* The reports with their bar charts (6ef3, WARLORD2.EXE 1.02): armies, cities, gold, production, winning.
 * layout is ds:0xdf6: the open tab, where texts and bars go, the longest bar at 0x4a. ranks is ds:0x4440: which
 * sides are hidden, then each side's value. */

/* 6ef3:0000: Opens the reports at a tab. */
void w2c_openReportsDialog(int16_t tab, uint8_t *open_tab, uint8_t *menu_locked);
/* 6ef3:0030: Draws the open tab: heading, map, chart and the line about the side itself. */
void w2c_drawReportsDialog(int16_t whole, uint8_t *menu_locked, const uint8_t *layout, const uint8_t *scenario,
    uint8_t *work);
/* 6ef3:026c: Shows the tabs; only production scrolls. */
void w2c_setReportsDialogLooks(const uint8_t *open_tab);
/* 6ef3:02d7: Opens another tab. */
void w2c_switchReportsTab(int16_t tab);
/* 6ef3:02e4: Closes the reports. */
void w2c_closeReportsDialog(void);
/* 6ef3:02fb: Fills in what the open tab shows per side; returns the side's own value, or its place for winning. */
int16_t w2c_computeSideReportRankings(uint8_t *layout, uint8_t *ranks, const uint8_t *scenario,
    const uint8_t *armies, const uint8_t *totals);
/* 6ef3:05ff: Draws the bars, 240 pixels for the longest, and their scale; production shows its list instead. */
void w2c_drawReportBarChart(const uint8_t *layout, uint8_t *ranks, uint8_t *picture, uint8_t *work);
/* 6ef3:093d: Shows the production list. */
void w2c_showReportsProductionTab(void);
/* 6ef3:0947: Each side's winning value, for the history. */
void w2c_queryOverallWinningRanks(uint8_t *open_tab, uint8_t *standings, const uint8_t *ranks);

#endif
