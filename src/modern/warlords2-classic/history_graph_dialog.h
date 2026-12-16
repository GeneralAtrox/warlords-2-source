#ifndef WARLORDS2_CLASSIC_HISTORY_GRAPH_DIALOG_H
#define WARLORDS2_CLASSIC_HISTORY_GRAPH_DIALOG_H

#include <stdint.h>

/* The history graphs (6d51, WARLORD2.EXE 1.02): cities, events, gold and winning per turn.
 * layout is ds:0xdc4: open tab, the graph's x, y, width and height, the event bar, texts. state is ds:0x4422: side
 * shown, the tab's reader, the marker line and what is under it, the history in memory, its turns, the turn shown. */

/* 6d51:0000: Opens the history; there is none before the second turn. */
void w2c_openHistoryDialog(int16_t tab, uint8_t *open_tab, uint8_t *menu_locked, uint8_t *state);
/* 6d51:0096: Draws the open tab, or only what changes with the turn. */
void w2c_drawHistoryDialog(int16_t whole, int16_t turn_changed, uint8_t *menu_locked, const uint8_t *layout,
    uint8_t *state, const uint8_t *turns, const uint8_t *scenario, uint8_t *work);
/* 6d51:034a: Draws the axes and a line per side. */
void w2c_plotHistoryGraphLines(const uint8_t *layout, uint8_t *state, const uint8_t *turns,
    const uint8_t *scenario, uint8_t *work);
/* 6d51:084e: Shows the tabs and the two turn buttons. */
void w2c_setHistoryDialogLooks(const uint8_t *layout, const uint8_t *state);
/* 6d51:08e2: Opens another tab. */
void w2c_switchHistoryTab(int16_t tab, uint8_t *open_tab);
/* 6d51:0908: One turn back or on, or the turn under the mouse. */
void w2c_inspectHistoryTurnAtCursor(int16_t step, const uint8_t *layout, uint8_t *state, uint8_t *work);
/* 6d51:09cf: Closes the history. */
void w2c_closeHistoryDialog(void);
/* 6d51:18da: Draws the bar under the events, filled up to the turn shown. */
void w2c_drawHistoryScrollbar(int16_t frame, const uint8_t *layout, const uint8_t *state, const uint8_t *scenario);

#endif
