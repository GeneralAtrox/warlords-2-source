#include "dlane9_report.h"

#define REPORT_HANDLER(offset) L9_FAR(0x43f8, offset)
enum { DIALOG_REPORT = 0xc, MODE_RANKINGS = 4, TOO_EARLY = 0x5e, TITLES = 0x5c, SUMMARIES = 0x5d };
enum { NOTHING = 0x1d90, TURN_NUMBER = 0x1d91 };   /* texts in the data segment */
enum { MOST_TURNS = 0xc9, CURSOR_COLOR = 0x66 };

/* Opens the report on cities, events, gold or who is winning; the rankings have a dialog of their own. The first
 * turn has no history yet. */
void w2d_openReport(int16_t chosen, int16_t *mode, w2d_report *report, const int16_t *files)
{
    *mode = chosen;
    if (chosen == MODE_RANKINGS) {
        W2D_CALL(w2d_l9_openRankings)();
        return;
    }
    if (W2D_CALL(w2d_l9_turn)() <= 1) {
        const uint32_t second = W2D_CALL(w2d_l9_text)(*files, TOO_EARLY, 1);
        W2D_CALL(w2d_l9_message)(W2D_CALL(w2d_l9_text)(*files, TOO_EARLY, 0), second);
        return;
    }
    report->turns = W2D_CALL(w2d_l9_turn)();
    if (report->turns > MOST_TURNS) report->turns = MOST_TURNS;
    report->turn = (int16_t)(report->turns - 1);
    W2D_CALL(w2d_l9_drawReport)(1, 1);
    W2D_CALL(w2d_l9_notifyView)();
}

/* The game's far address of a graph's reader stands for the reader, as the original keeps it. */
static uint8_t *values_of(uint32_t reader, int16_t turn, uint8_t *history)
{
    if (reader == REPORT_CITIES) return w2d_getNumCitiesHistory(turn, history);
    if (reader == REPORT_GOLD) return w2d_getGoldHistory(turn, history);
    return w2d_getWinHistory(turn, history);
}

/* Draws the upright line at the turn shown and keeps the pixels under it for w2d_setReportTurn. */
static void draw_cursor(const w2d_report *report, const int16_t *graph, int16_t *cursor, int16_t *under)
{
    const int16_t x = (int16_t)(graph[RECT_X] + report->turn * graph[RECT_W] / (int16_t)(report->turns - 1));
    cursor[CURSOR_RIGHT] = cursor[CURSOR_X] = x;
    cursor[CURSOR_Y] = (int16_t)(graph[RECT_Y] - 2);
    cursor[CURSOR_BOTTOM] = (int16_t)(graph[RECT_Y] + graph[RECT_H] + 6);
    for (int16_t i = 0; i < UNDER_CURSOR; i++)
        under[i] = W2D_CALL(w2d_l9_getPixel)(cursor[CURSOR_X], (int16_t)(cursor[CURSOR_Y] + i));
    W2D_CALL(w2d_l9_setColor)(CURSOR_COLOR);
    W2D_CALL(w2d_l9_line)(cursor[CURSOR_X], cursor[CURSOR_Y], cursor[CURSOR_RIGHT], cursor[CURSOR_BOTTOM]);
}

/* Names the side that is winning, the first of equals, or gives the player's own value. */
static void write_summary(const int16_t *mode, const w2d_report *report, int16_t side, const int16_t *files,
    uint32_t reader, uint8_t *history, uint8_t *line)
{
    if (*mode != REPORT_MODE_WINNING) {
        const int16_t value = l9_word(values_of(reader, report->turn, history), 2 * side);
        W2D_CALL(w2d_l9_sprintfValue)(line, W2D_CALL(w2d_l9_text)(*files, SUMMARIES, *mode), report->turn,
            value);
        return;
    }
    const uint8_t *scores = w2d_getWinHistory(report->turn, history);
    int16_t best = 0, leader = 0;
    for (int16_t i = 0; i < SIDES; i++)
        if (l9_word(scores, 2 * i) > best) {
            best = l9_word(scores, 2 * i);
            leader = i;
        }
    W2D_CALL(w2d_l9_sprintfEntry)(line, W2D_CALL(w2d_l9_text)(*files, SUMMARIES, *mode), report->turn,
        L9_GAME(leader * PLAYER_SIZE));
}

/* Draws the whole report (all) or what changes with the turn shown (turn). cursor is the line of draw_cursor,
 * under the pixels it covers, line the original's scratch text. */
void w2d_drawReport(uint8_t all, uint8_t turn, const int16_t *mode, const w2d_report *report, const int16_t *dialogs,
    const int16_t *files, const int16_t *side, const int16_t *graph, const uint32_t *reader, uint8_t *history,
    int16_t *cursor, int16_t *under, uint8_t *line)
{
    if (all) {
        if (*dialogs > 0) {
            W2D_CALL(w2d_l9_restoreArea)(0xf8, 0x67, 0x26e, 0x11a);
            W2D_CALL(w2d_l9_setText)(2, L9_DATA(NOTHING));
            W2D_CALL(w2d_l9_refresh)();
        } else {
            if (!W2D_CALL(w2d_l9_loadHistory)()) return;
            W2D_CALL(w2d_l9_openDialog)(DIALOG_REPORT, REPORT_HANDLER(0x98), REPORT_HANDLER(0x9d),
                REPORT_HANDLER(0x89), REPORT_HANDLER(0x8e), REPORT_HANDLER(0x93));
        }
        W2D_CALL(w2d_l9_setText)(1, W2D_CALL(w2d_l9_text)(*files, TITLES, *mode));
    }
    if (!all && !turn) return;
    W2D_CALL(w2d_l9_sprintfTurn)(line, L9_DATA(TURN_NUMBER), report->turn);
    W2D_CALL(w2d_l9_setLine)(3, line);
    if (*mode == REPORT_MODE_EVENTS) {
        if (all) W2D_CALL(w2d_l9_drawTimeline)(1);
        W2D_CALL(w2d_l9_drawReportEvents)();
        if (!all) W2D_CALL(w2d_l9_drawTimeline)(0);
    } else {
        if (all) W2D_CALL(w2d_l9_drawReportGraph)();
        draw_cursor(report, graph, cursor, under);
        write_summary(mode, report, *side, files, *reader, history, line);
        W2D_CALL(w2d_l9_setLine)(2, line);
    }
    W2D_CALL(w2d_l9_drawStrategicCities)(0, 0, W2D_CALL(w2d_l9_cityOwners)(report->turn));
    W2D_CALL(w2d_l9_drawStrategicMarks)(0, 0);
}

/* Empty in the original, and nothing calls it. */
void w2d_unusedReportHook(void)
{
}

void w2d_setReportMode(int16_t chosen, int16_t *mode)
{
    if (*mode == REPORT_MODE_EVENTS) W2D_CALL(w2d_l9_restoreArea)(0x110, 0x11a, 0x26e, 0x131);
    *mode = chosen;
    W2D_CALL(w2d_l9_drawReport)(1, 1);
    W2D_CALL(w2d_l9_notifyView)();
}

/* Moves by value turns, or to the turn at screen column value (place). */
void w2d_setReportTurn(int16_t value, uint8_t place, const int16_t *mode, w2d_report *report, const int16_t *graph,
    const int16_t *timeline, const int16_t *cursor, const int16_t *under)
{
    if (place) {
        const int16_t *area = *mode == REPORT_MODE_EVENTS ? timeline : graph;
        const float share = (float)((double)(value - area[RECT_X]) / area[RECT_W]);
        const int16_t turn = (int16_t)((int16_t)((double)(int16_t)(report->turns - 1) * share) + 1);
        if (turn == report->turn) return;
        report->turn = turn;
    } else {
        report->turn += value;
    }
    if (*mode != REPORT_MODE_EVENTS)
        for (int16_t i = 0; i < UNDER_CURSOR; i++) {
            W2D_CALL(w2d_l9_setColor)(under[i]);
            W2D_CALL(w2d_l9_setPixel)(cursor[CURSOR_X], (int16_t)(cursor[CURSOR_Y] + i));
        }
    W2D_CALL(w2d_l9_drawReport)(0, 1);
    W2D_CALL(w2d_l9_notifyView)();
}

void w2d_closeReport(void)
{
    W2D_CALL(w2d_l9_freeHistory)();
    W2D_CALL(w2d_l9_closeDialog)();
    W2D_CALL(w2d_l9_redrawMain)(0, 1, 0);
}

/* The graph takes clicks in area 1, the timeline of the events in area 2. */
void w2d_reportLegal(const int16_t *mode, const w2d_report *report)
{
    for (int16_t i = 0; i < 4; i++)
        W2D_CALL(w2d_l9_setButton)((int16_t)(i + 4), *mode == i ? BUTTON_HELD : BUTTON_UP);
    W2D_CALL(w2d_l9_setButton)(2, report->turn == 1 ? BUTTON_OFF : BUTTON_UP);
    W2D_CALL(w2d_l9_setButton)(3, report->turns - 1 == report->turn ? BUTTON_OFF : BUTTON_UP);
    if (*mode != REPORT_MODE_EVENTS) {
        W2D_CALL(w2d_l9_enableArea)(1);
        W2D_CALL(w2d_l9_disableArea)(2);
    } else {
        W2D_CALL(w2d_l9_disableArea)(1);
        W2D_CALL(w2d_l9_enableArea)(2);
    }
    W2D_CALL(w2d_l9_setButton)(1, BUTTON_UP);
    W2D_CALL(w2d_l9_refresh)();
}

static void press_button(int16_t button)
{
    static const int16_t modes[4] = {REPORT_MODE_CITIES, REPORT_MODE_EVENTS, REPORT_MODE_GOLD, REPORT_MODE_WINNING};
    if (button == 1) W2D_CALL(w2d_l9_closeReport)();
    else if (button == 2) W2D_CALL(w2d_l9_setReportTurn)(-1, 0);
    else if (button == 3) W2D_CALL(w2d_l9_setReportTurn)(1, 0);
    else if (button >= 4 && button <= 7) W2D_CALL(w2d_l9_setReportMode)(modes[button - 4]);
}

/* A press on the graph or the timeline goes to that turn; a drag follows while it stays in the area of the press. */
static void point_at(const int16_t *event, int16_t *pressed)
{
    if (event[EVENT_TYPE] != EVENT_PAD_MOVE) *pressed = W2D_CALL(w2d_l9_areaAt)(event[EVENT_X], event[EVENT_Y]);
    const int16_t area = W2D_CALL(w2d_l9_areaAt)(event[EVENT_X], event[EVENT_Y]);
    if (area == *pressed && (area == 1 || area == 2)) W2D_CALL(w2d_l9_setReportTurn)(event[EVENT_X], 1);
}

int16_t w2d_reportEvent(int16_t *event, int16_t *pressed)
{
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] == KEY_CAPTURE) W2D_CALL(w2d_l9_screenCapture)();
        break;
    case EVENT_BUTTON:
        press_button(event[EVENT_MESSAGE]);
        break;
    case EVENT_PAD_DOWN:
        if (l9_long(event, EVENT_DATA) != 2) {
            point_at(event, pressed);
            break;
        }
        event[EVENT_TYPE] = EVENT_HELP;
        return w2d_reportEvent(event, pressed);
    case EVENT_PAD_MOVE:
        point_at(event, pressed);
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l9_inspectDialog)(DIALOG_REPORT, event);
        break;
    }
    return 0;
}

void w2d_reportCursor(void)
{
    W2D_CALL(w2d_l9_setCursor)(CURSOR_POINTER);
}

void w2d_reportPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED) W2D_CALL(w2d_l9_dropShadow)(DIALOG_REPORT);
    if (phase == PHASE_ON_TOP) W2D_CALL(w2d_l9_notifyView)();
}

/* The dialog toolkit asks for a drawing routine; the report draws itself in w2d_drawReport. */
void w2d_reportDraw(void)
{
}
