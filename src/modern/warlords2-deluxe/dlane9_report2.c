#include <stdio.h>

#include "dlane9_report.h"

/* Texts in the data segment */
enum { ZERO = 0x1d9c, FIRST_TURN = 0x1da1, TURNS = 0x1da3 };
enum { AXIS_COLOR = 0x7f, AXIS_SHADOW = 1, TICK = 4 };
enum { EVENT_TOP = 0x72, EVENT_ROW = 17, EVENT_LEFT = 0x108, TEXT_LEFT = 0x118 };

static void draw_axes(int16_t color, int16_t x, int16_t y, int16_t w, int16_t h)
{
    const int16_t base = (int16_t)(y + h - 1);
    W2D_CALL(w2d_l9_setColor)(color);
    W2D_CALL(w2d_l9_column)(x, y, h);
    W2D_CALL(w2d_l9_row)(x, base, w);
    W2D_CALL(w2d_l9_row)((int16_t)(x - TICK), y, TICK);
    W2D_CALL(w2d_l9_row)((int16_t)(x - TICK), (int16_t)(y + h / 2), TICK);
    W2D_CALL(w2d_l9_row)((int16_t)(x - TICK), base, TICK);
    W2D_CALL(w2d_l9_column)(x, base, TICK);
    W2D_CALL(w2d_l9_column)((int16_t)(x + w / 2), base, TICK);
    W2D_CALL(w2d_l9_column)((int16_t)(x + w - 1), base, TICK);
}

static void draw_label(int x, int y, uint32_t text, int16_t align)
{
    W2D_CALL(w2d_l9_drawText)(SMALL_FONT, (int16_t)x, (int16_t)y, text, FACE, EDGE, SHADOW, STYLE, align);
}

static void draw_number(int x, int y, uint8_t *number, int16_t align)
{
    W2D_CALL(w2d_l9_drawLine)(SMALL_FONT, (int16_t)x, (int16_t)y, number, FACE, EDGE, SHADOW, STYLE, align);
}

static void draw_labels(const w2d_report *report, const int16_t *graph, int16_t top, uint8_t *number)
{
    const int x = graph[RECT_X], y = graph[RECT_Y], w = graph[RECT_W], h = graph[RECT_H];
    sprintf((char *)number, "%d", top);
    draw_label(x - 8, y + h - 8, L9_DATA(ZERO), ALIGN_RIGHT);
    draw_number(x - 8, y - 6, number, ALIGN_RIGHT);
    sprintf((char *)number, "%d", report->turns - 1);
    draw_label(x, y + h + 8, L9_DATA(FIRST_TURN), ALIGN_CENTRE);
    draw_number(x + w + 8, y + h + 8, number, ALIGN_RIGHT);
    draw_label(x + w / 2, y + h + 8, L9_DATA(TURNS), ALIGN_CENTRE);
}

typedef uint8_t *(*history_reader)(int16_t turn, uint8_t *history);

static int16_t highest(history_reader read, int16_t top, const w2d_report *report, uint8_t *history)
{
    for (int16_t turn = 1; turn <= report->turns - 1; turn++) {
        const uint8_t *values = read(turn, history);
        for (int side = 0; side < SIDES; side++)
            if (l9_word(values, 2 * side) > top) top = l9_word(values, 2 * side);
    }
    return top;
}

/* Draws the graph of cities, gold or who is winning: the axes, their labels and a line for each side. colors gives
 * each side's colour and palette the pixel for it. number is the original's scratch text. */
void w2d_drawReportGraph(const int16_t *mode, const w2d_report *report, const int16_t *graph, const int16_t *colors,
    const int8_t *palette, uint8_t *history, uint32_t *reader, uint8_t *number)
{
    const int16_t x = graph[RECT_X], y = graph[RECT_Y], w = graph[RECT_W], h = graph[RECT_H];
    history_reader read = w2d_getNumCitiesHistory;
    int16_t top = 10;
    *reader = REPORT_CITIES;
    if (*mode == REPORT_MODE_GOLD) {
        *reader = REPORT_GOLD;
        read = w2d_getGoldHistory;
        top = 500;
    } else if (*mode == REPORT_MODE_WINNING) {
        *reader = REPORT_WINNING;
        read = w2d_getWinHistory;
        top = 100;
    }
    top = highest(read, top, report, history);
    draw_axes(AXIS_SHADOW, (int16_t)(x - 1), (int16_t)(y - 1), w, h);
    draw_axes(AXIS_COLOR, x, y, w, h);
    draw_labels(report, graph, top, number);

    const int16_t base = (int16_t)(y + h - 1);
    int16_t lastX = (int16_t)(x + 1), lastY[SIDES];
    for (int side = 0; side < SIDES; side++)
        lastY[side] = base;
    for (int16_t turn = 1; turn <= report->turns - 1; turn++) {
        const uint8_t *values = read(turn, history);
        const int16_t nextX = (int16_t)(x + turn * w / (report->turns - 1));
        for (int side = 0; side < SIDES; side++) {
            const float share = (float)((double)l9_word(values, 2 * side) / top);
            const int16_t nextY = (int16_t)(base - (int16_t)((double)h * share));
            if (nextY != base || lastY[side] != base) {
                W2D_CALL(w2d_l9_setColor)(palette[colors[side]]);
                W2D_CALL(w2d_l9_line)(lastX, lastY[side], nextX, nextY);
            }
            lastY[side] = nextY;
        }
        lastX = nextX;
    }
}

/* Lists the shown turn's events, each with its side's shield, and the second side's behind those that have one. */
void w2d_drawReportEvents(const w2d_report *report, const uint8_t *history, const int16_t *cities)
{
    W2D_CALL(w2d_l9_restoreArea)(0xf8, 0x67, 0x26e, 0x11a);
    const uint8_t *events = w2d_getEventHistory(report->turn, (uint8_t *)history, cities);
    for (int16_t i = 0; i < l9_word(events, 0); i++) {
        const uint8_t *event = events + 2 + i * TURN_EVENT_SIZE;
        const int16_t y = (int16_t)(EVENT_TOP + i * EVENT_ROW);
        W2D_CALL(w2d_l9_drawShield)((int8_t)event[EVENT_SIDE], 1, 0, EVENT_LEFT, y);
        const uint32_t text = W2D_CALL(w2d_l9_eventText)(event[EVENT_KIND], l9_word(event, EVENT_A),
            l9_word(event, EVENT_B), (uint8_t *)event + EVENT_NAME);
        W2D_CALL(w2d_l9_drawText)(SMALL_FONT, TEXT_LEFT, (int16_t)(y - 1), text, FACE, EDGE, SHADOW, STYLE, ALIGN_LEFT);
        if (event[EVENT_KIND] < 8 || event[EVENT_KIND] > 10) continue;
        const int16_t width = W2D_CALL(w2d_l9_textWidth)(text, SMALL_FONT);
        W2D_CALL(w2d_l9_drawShield)(l9_word(event, EVENT_B), 1, 0, (int16_t)(TEXT_LEFT + (width & ~7) + 16), y);
    }
}

/* Draws how far the shown turn is along the game, with its frame (all). */
void w2d_drawTimeline(uint8_t all, const w2d_report *report, const int16_t *frame, const int16_t *timeline,
    const int16_t *side, const int16_t *colors, const int16_t *restColors)
{
    if (all) {
        int16_t x = frame[RECT_X], y = frame[RECT_Y];
        int16_t right = (int16_t)(x + frame[RECT_W]), bottom = (int16_t)(y + frame[RECT_H]);
        W2D_CALL(w2d_l9_bevel)(x, y, right, bottom, EDGE, SHADOW);
        x++, y++, right--, bottom--;
        W2D_CALL(w2d_l9_bevel)(x, y, right, bottom, EDGE, SHADOW);
        x++, y++, right--, bottom--;
        W2D_CALL(w2d_l9_setColor)(1);
        W2D_CALL(w2d_l9_box)(x, y, right, bottom);
    }
    const int16_t x = timeline[RECT_X], y = timeline[RECT_Y], w = timeline[RECT_W];
    const int16_t bottom = (int16_t)(y + timeline[RECT_H]);
    int16_t done = (int16_t)(report->turn * w / (report->turns - 1));
    if (done > w) done = w;
    W2D_CALL(w2d_l9_setColor)(colors[*side]);
    W2D_CALL(w2d_l9_fill)(x, y, (int16_t)(x + done), bottom);
    if (w - 8 > done) {
        W2D_CALL(w2d_l9_setColor)(restColors[*side]);
        W2D_CALL(w2d_l9_fill)((int16_t)(x + done), y, (int16_t)(x + w), bottom);
    }
}
