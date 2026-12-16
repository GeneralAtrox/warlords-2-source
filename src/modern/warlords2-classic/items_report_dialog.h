#ifndef WARLORDS2_CLASSIC_ITEMS_REPORT_DIALOG_H
#define WARLORDS2_CLASSIC_ITEMS_REPORT_DIALOG_H

#include <stdint.h>

/* The heroes' items report (66d4, WARLORD2.EXE 1.02). */

/* 66d4:0c21: Opens the items report. */
void w2c_openItemsReportDialog(uint8_t *menu_locked);
/* 66d4:0c50: Lists the fourteen items by kind and strength. */
void w2c_drawItemsReportDialog(const uint8_t *items, uint8_t *message);
/* 66d4:0f0c: Shows the report's buttons. */
void w2c_setItemsReportLooks(void);
/* 66d4:0f2d: Closes the report. */
void w2c_closeItemsReportDialog(void);
/* 66d4:0f4e: The help pages about items. */
void w2c_showItemsReportHelp(void);

#endif
