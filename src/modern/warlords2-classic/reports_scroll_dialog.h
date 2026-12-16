#ifndef WARLORDS2_CLASSIC_REPORTS_SCROLL_DIALOG_H
#define WARLORDS2_CLASSIC_REPORTS_SCROLL_DIALOG_H

#include <stdint.h>

/* The production report's list (6f8c, WARLORD2.EXE 1.02). The record of new armies (ds:0x4464) holds 100 bytes
 * each of kind, army type, city and destination, then the count at 0x320. rows is ds:0x4460: last and first row shown. */

/* 6f8c:06bd: Cities whose new army was reported start their next one. */
void w2c_restartReportedProduction(uint8_t **record, uint8_t *cities);
/* 6f8c:0805: Shows the list from its first row. */
void w2c_openProductionReportTab(uint8_t **record, uint8_t *rows, uint8_t *shown);
/* 6f8c:086e: Draws five rows: number, army and where it went. */
void w2c_drawProductionReportTab(int16_t clear, uint8_t **record, const uint8_t *rows, const uint8_t *shown,
    const uint8_t *scenario, uint8_t *work);
/* 6f8c:0a33: Scroll buttons, on where there is more. */
void w2c_setProductionScrollLooks(uint8_t **record, const uint8_t *rows);
/* 6f8c:0abd: One row up. */
void w2c_scrollProductionLineUp(uint8_t *rows, uint8_t *shown);
/* 6f8c:0af5: One row down. */
void w2c_scrollProductionLineDown(uint8_t *rows, uint8_t *shown);
/* 6f8c:0b29: Five rows up. */
void w2c_scrollProductionPageUp(uint8_t **record, uint8_t *rows, uint8_t *shown);
/* 6f8c:0b91: Five rows down. */
void w2c_scrollProductionPageDown(uint8_t **record, uint8_t *rows, uint8_t *shown);

#endif
