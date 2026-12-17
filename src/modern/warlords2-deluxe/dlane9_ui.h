#ifndef W2D_DLANE9_UI_H
#define W2D_DLANE9_UI_H

#include <stdint.h>

/* Deluxe 2.2.4's combat window, fight and event reports, history graphs, hero list and help. The original keeps the
 * game in fixed data; here each routine takes the data it uses, in the original byte layout. */

/* w2d_openInterrupt's answers */
enum { W2D_INTERRUPT_CONTINUE = 3, W2D_INTERRUPT_PLAYERS = 4, W2D_INTERRUPT_TELL = 5 };

/* The turns the history has, one more than the last it can show, and the turn shown */
typedef struct { int16_t turns, turn; } w2d_report;

/* What w2d_turnUpdateHistory writes for a turn, laid out as the original's locals */
typedef struct {
    uint8_t events[220];
    int16_t winning[8], gold[8];
    uint8_t owners[100];
    int16_t eventCount, eventSize, ownerSize;
} w2d_history_turn;

/* dlane9_menu.c */
int16_t w2d_openInterrupt(void);
void w2d_interruptLegal(void);
int16_t w2d_interruptEvent(const int16_t *event);
void w2d_interruptCursor(void);
void w2d_interruptPrePost(int16_t phase);
void w2d_interruptDraw(void);
void w2d_openHelp(int16_t dialog, int16_t control, int16_t x, int16_t y, uint8_t *count, uint8_t *record);
uint8_t w2d_isSquareInView(int16_t x, int16_t y, const int16_t *view);

/* dlane9_combat.c */
void w2d_openCombat(const uint8_t *battle, int16_t *messageY);
void w2d_combatLegal(void);
int16_t w2d_combatEvent(const int16_t *event);
void w2d_combatCursor(void);
void w2d_combatPrePost(int16_t phase);
void w2d_combatDraw(void);
void w2d_drawCombatMessage(uint32_t text, int16_t *messageY);
void w2d_endCombat(const int16_t *side, const int16_t *levels, const uint8_t *paced, uint8_t *redraw);
void w2d_drawCombatAnimation(int16_t x, int16_t y, uint8_t pause);
void w2d_drawCombatLosses(const uint8_t *battle, const int16_t *x, const int16_t *y, int16_t *left, int16_t *right);
void w2d_drawCombatLines(int16_t guarded, uint8_t *battle, const uint8_t *guards, int16_t *total, const int16_t *grid,
    int16_t *x, int16_t *y);

/* dlane9_frpt.c */
void w2d_openFrpt(const int16_t *page);
void w2d_frptLegal(const uint8_t *popups, const int8_t *filter, const int16_t *page);
int16_t w2d_frptEvent(const int16_t *event, int16_t *page, int8_t *filter);
void w2d_frptCursor(void);
void w2d_frptPrePost(int16_t phase);
void w2d_frptDraw(void);
void w2d_selectFrpt(const uint8_t *popups, int16_t *page, const uint8_t *reports, const int16_t *side);
void w2d_endTurnFrpt(int16_t side, uint8_t *reports, const uint8_t *popups, const uint8_t *watching,
    const int16_t *levels, const int16_t *current, int16_t *page);
void w2d_updateFrpt(const uint8_t *report, uint8_t *reports, const uint8_t *popups, const uint8_t *watching,
    const int16_t *levels, const uint8_t *players, const int8_t *filter, int16_t *page);
uint8_t w2d_initFrpt(uint8_t *ready, uint8_t **reports);
void w2d_firstFrpt(const uint8_t *reports, const int16_t *side, int16_t *page);
int16_t w2d_frptAt(int16_t ordinal, const uint8_t *reports, const int16_t *side);
int16_t w2d_findClosestFight(int16_t x, int16_t y, const uint8_t *reports, const int16_t *side);
int16_t w2d_frptHandle(const int16_t *handle);
uint8_t *w2d_frptTable(uint8_t *reports);
uint32_t w2d_frptTableBlock(uint8_t *reports);

/* dlane9_frpt2.c */
void w2d_drawFrpt(int16_t *page, const uint8_t *reports, const int16_t *side, uint8_t *report, uint8_t *outcome,
    uint8_t *line);
void w2d_drawFrptIcons(const uint8_t *reports, const int16_t *side, const int16_t *shown);

/* dlane9_rptevt.c */
void w2d_openRptevt(void);
void w2d_rptevtLegal(const int16_t *page);
int16_t w2d_rptevtEvent(const int16_t *event, int16_t *page);
void w2d_rptevtCursor(void);
void w2d_rptevtPrePost(int16_t phase);
void w2d_rptevtDraw(void);
int16_t w2d_sideEvent(int16_t turn, int16_t side, int16_t index, uint8_t *event, const uint8_t *history,
    const int16_t *cities);
void w2d_countEventHeroes(const uint8_t *watching, const uint8_t *hero, const uint8_t *heroNames, const int16_t *side,
    int16_t *page, const uint8_t *history, const int16_t *cities);
void w2d_eventHeroName(int16_t index, uint8_t *name, const int16_t *side, const uint8_t *history,
    const int16_t *cities);
void w2d_drawRptevt(const int16_t *page, uint8_t *name, const int16_t *side, const uint8_t *cities,
    const uint8_t *sites, const uint8_t *history, const int16_t *cityCount, uint8_t *event, uint8_t *line);
void w2d_drawEventRoute(int16_t x, int16_t y, int16_t toX, int16_t toY);
void w2d_drawEventMark(int16_t x, int16_t y, int16_t color);

/* dlane9_history.c */
uint8_t *w2d_getNumCitiesHistory(int16_t turn, uint8_t *history);
uint8_t *w2d_getCityHistory(int16_t turn, uint8_t *history);
uint8_t *w2d_getWinHistory(int16_t turn, uint8_t *history);
uint8_t *w2d_getGoldHistory(int16_t turn, uint8_t *history);
uint8_t *w2d_getEventHistory(int16_t turn, uint8_t *history, const int16_t *cities);
uint32_t w2d_getNumCitiesHistoryBlock(int16_t turn, uint8_t *history);
uint32_t w2d_getCityHistoryBlock(int16_t turn, uint8_t *history);
uint32_t w2d_getWinHistoryBlock(int16_t turn, uint8_t *history);
uint32_t w2d_getGoldHistoryBlock(int16_t turn, uint8_t *history);
uint32_t w2d_getEventHistoryBlock(int16_t turn, uint8_t *history, const int16_t *cities);
void w2d_initEventRecords(uint8_t *events);
void w2d_addEventRecord(int16_t side, int8_t kind, int16_t a, int16_t b, const char *name, uint8_t *events);
int16_t w2d_collectEventRecords(uint8_t *out, int16_t *size, uint8_t *events);
uint8_t w2d_loadHistory(const int16_t *files, int32_t *size, uint8_t **history, uint32_t *frame);
void w2d_freeHistory(uint8_t *history, uint32_t *frame);
void w2d_turnUpdateHistory(const int16_t *files, int32_t *size, int16_t *length, const uint8_t *cities,
    const int16_t *cityCount, const uint8_t *map, const uint8_t *terrain, const uint8_t *players,
    uint8_t *sideCities, w2d_history_turn *work);

/* dlane9_eventtext.c */
uint32_t w2d_eventText(int8_t kind, int16_t a, int16_t b, const uint8_t *name, const int16_t *files, uint8_t *text);

/* dlane9_report.c */
void w2d_openReport(int16_t chosen, int16_t *mode, w2d_report *report, const int16_t *files);
void w2d_drawReport(uint8_t all, uint8_t turn, const int16_t *mode, const w2d_report *report, const int16_t *dialogs,
    const int16_t *files, const int16_t *side, const int16_t *graph, const uint32_t *reader, uint8_t *history,
    int16_t *cursor, int16_t *under, uint8_t *line);
void w2d_unusedReportHook(void);
void w2d_setReportMode(int16_t chosen, int16_t *mode);
void w2d_setReportTurn(int16_t value, uint8_t place, const int16_t *mode, w2d_report *report, const int16_t *graph,
    const int16_t *timeline, const int16_t *cursor, const int16_t *under);
void w2d_closeReport(void);
void w2d_reportLegal(const int16_t *mode, const w2d_report *report);
int16_t w2d_reportEvent(int16_t *event, int16_t *pressed);
void w2d_reportCursor(void);
void w2d_reportPrePost(int16_t phase);
void w2d_reportDraw(void);

/* dlane9_report2.c */
void w2d_drawReportGraph(const int16_t *mode, const w2d_report *report, const int16_t *graph, const int16_t *colors,
    const int8_t *palette, uint8_t *history, uint32_t *reader, uint8_t *number);
void w2d_drawReportEvents(const w2d_report *report, const uint8_t *history, const int16_t *cities);
void w2d_drawTimeline(uint8_t all, const w2d_report *report, const int16_t *frame, const int16_t *timeline,
    const int16_t *side, const int16_t *colors, const int16_t *restColors);

/* dlane9_herolst.c */
void w2d_openHerolst(const int16_t *files, const int16_t *armyCount, const uint8_t *armies, const int16_t *side,
    const int16_t *classes, const uint8_t *progress, uint8_t *line);

#endif
