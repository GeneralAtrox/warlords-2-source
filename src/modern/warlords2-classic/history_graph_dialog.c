#include "history_graph_dialog.h"
#include "history_file_events.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

enum { CITY_TAB, EVENT_TAB, GOLD_TAB, WINNING_TAB, TRIUMPHS_TAB };
/* layout, from ds:0xdc4, and state, from ds:0x4422 */
enum { OPEN_TAB = 0, LEFT = 2, TOP = 4, WIDTH = 6, HEIGHT = 8, BAR_FRAME = 10, BAR = 18, ZERO_TEXT = 0x25,
    ONE_TEXT = 0x2a, TURNS_TEXT = 0x2c };
enum { READER = 2, MARKER = 6, UNDER_MARKER = 14, TURNS = 0x1a, TURN = 0x1c };
/* The readers' addresses in the overlay, and what each reads of a turn's record. */
#define READ_CITIES 0x30420084u
#define READ_GOLD 0x30420093u
#define READ_WINNING 0x3042008eu

static const uint8_t *values(const uint8_t *state, const uint8_t *turns, int turn)
{
    uint32_t reader = l4_long(state, READER);
    int part = reader == READ_GOLD ? 2 : reader == READ_WINNING ? 18 : 34;
    return turns + w2c_historyTurn(turns, turn) + part;
}

void w2c_openHistoryDialog(int16_t tab, uint8_t *open_tab, uint8_t *menu_locked, uint8_t *state)
{
    l4_put(open_tab, 0, tab);
    if (tab == TRIUMPHS_TAB) {
        W2C_CALL(w2c_l4OpenTriumphs)();
        return;
    }
    if (W2C_CALL(w2c_l4GameTurn)() <= 1) {
        uint32_t second = W2C_CALL(w2c_l4Text)(0x5d, 1);
        W2C_CALL(w2c_l4WaitBoxTwo)(W2C_CALL(w2c_l4Text)(0x5d, 0), second);
        return;
    }
    int turns = W2C_CALL(w2c_l4GameTurn)();
    l4_put(state, TURNS, turns > 201 ? 201 : turns);
    l4_put(state, TURN, l4_word(state, TURNS) - 1);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4MemoryTrim)();
    W2C_CALL(w2c_l4DrawHistory)(1, 1);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(0x13);
    W2C_CALL(w2c_l4HistoryLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

static void draw_heading(int tab, uint8_t *menu_locked)
{
    if (l4_word(menu_locked, 0)) {
        W2C_CALL(w2c_l4RestoreRect)(0, 0, 0, 0x10f);
        if (tab != EVENT_TAB) W2C_CALL(w2c_l4RestoreRect)(0, 0x54, 0, 0x1e);
    } else {
        l4_put(menu_locked, 0, 1);
        W2C_CALL(w2c_l4DialogOpen)(10);
        W2C_CALL(w2c_l4LoadHistory)();
    }
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x1b0, 0x40, W2C_CALL(w2c_l4Text)(0x5b, (int16_t)tab));
}

static void draw_marker(const uint8_t *state, int16_t colour)
{
    const uint8_t *line = state + MARKER;
    W2C_CALL(w2c_l4Pen)(colour);
    W2C_CALL(w2c_l4Segment)(l4_word(line, 0), l4_word(line, 2), l4_word(line, 4), l4_word(line, 6),
        l4_long(state, UNDER_MARKER));
}

/* The x of a turn in the graph. */
static int16_t turn_x(const uint8_t *layout, const uint8_t *state, int turn)
{
    return (int16_t)(l4_word(layout, LEFT) + turn * l4_word(layout, WIDTH) / (l4_word(state, TURNS) - 1));
}

/* The marker, then the side's own number of that turn, or who leads. */
static void draw_turn_line(int tab, const uint8_t *layout, uint8_t *state, const uint8_t *turns, const uint8_t *scenario,
    uint8_t *work)
{
    int16_t turn = l4_word(state, TURN), x = turn_x(layout, state, turn);
    l4_put(state, MARKER, x);
    l4_put(state, MARKER + 4, x);
    l4_put(state, MARKER + 2, l4_word(layout, TOP) - 2);
    l4_put(state, MARKER + 6, l4_word(layout, TOP) + l4_word(layout, HEIGHT) + 6);
    draw_marker(state, 13);
    if (tab == WINNING_TAB) {
        const uint8_t *winning = turns + w2c_historyTurn(turns, turn) + 18;
        int best = 0, leader = 0;
        for (int side = 0; side < 8; ++side)
            if (l4_word(winning, 2 * side) > best) best = l4_word(winning, 2 * (leader = side));
        W2C_CALL(w2c_l4FormatTurnName)(work, W2C_CALL(w2c_l4Text)(0x5c, (int16_t)tab), turn,
            scenario + SCN_NAME_BYTES * leader);
    } else
        W2C_CALL(w2c_l4FormatTurnWord)(work, W2C_CALL(w2c_l4Text)(0x5c, (int16_t)tab), turn,
            l4_word(values(state, turns, turn), 2 * l4_word(scenario, SCN_SIDE)));
    W2C_CALL(w2c_l4RestoreArea)(0, 0x102, 0x150, 20);
    W2C_CALL(w2c_l4TextCentredOwn)(0x1b0, 0x13e, work);
}

void w2c_drawHistoryDialog(int16_t whole, int16_t turn_changed, uint8_t *menu_locked, const uint8_t *layout,
    uint8_t *state, const uint8_t *turns, const uint8_t *scenario, uint8_t *work)
{
    int tab = l4_word(layout, OPEN_TAB), any = whole || turn_changed;
    W2C_CALL(w2c_l4MouseHide)();
    if (whole) draw_heading(tab, menu_locked);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    if (any) {
        W2C_CALL(w2c_l4RestoreArea)(16, 0x122, 80, 20);
        sprintf((char *)work, "Turn %d", l4_word(state, TURN));
        W2C_CALL(w2c_l4TextCentredOwn)(0x138, 0x15e, work);
    }
    if (whole && tab != EVENT_TAB) W2C_CALL(w2c_l4PlotHistory)();
    else if (whole) W2C_CALL(w2c_l4HistoryBar)(1);
    if (any && tab == EVENT_TAB) {
        W2C_CALL(w2c_l4HistoryEvents)();
        if (!whole) W2C_CALL(w2c_l4HistoryBar)(0);
    }
    if (any && tab != EVENT_TAB) draw_turn_line(tab, layout, state, turns, scenario, work);
    if (whole) W2C_CALL(w2c_l4DrawMap)(0, 0, 0, 0);
    if (any) {
        uint32_t owners = l4_long(state, 18) + (uint32_t)w2c_historyTurn(turns, l4_word(state, TURN)) + 50;
        W2C_CALL(w2c_l4MapArmies)(0, 0, owners);
        W2C_CALL(w2c_l4ShowMap)(0, 0);
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 80);
}

/* Both axes with three ticks each, up and left of the graph by shift. */
static void draw_axes(const uint8_t *layout, int16_t shift)
{
    int16_t x = l4_word(layout, LEFT) - shift, y = l4_word(layout, TOP) - shift;
    int16_t width = l4_word(layout, WIDTH), height = l4_word(layout, HEIGHT), bottom = y + height - 1;
    W2C_CALL(w2c_l4Line)(x, y, height);
    W2C_CALL(w2c_l4Rule)(x, bottom, width);
    W2C_CALL(w2c_l4Rule)(x - 4, y, 4);
    W2C_CALL(w2c_l4Rule)(x - 4, y + height / 2, 4);
    W2C_CALL(w2c_l4Rule)(x - 4, bottom, 4);
    W2C_CALL(w2c_l4Line)(x, bottom, 4);
    W2C_CALL(w2c_l4Line)(x + width / 2, bottom, 4);
    W2C_CALL(w2c_l4Line)(x + width - 1, bottom, 4);
}

/* The tab's reader, and the top of its scale: at least 10 cities, 500 gold or 100 for winning. */
static int scale_top(int tab, uint8_t *state, const uint8_t *turns)
{
    int top = tab == GOLD_TAB ? 500 : tab == WINNING_TAB ? 100 : 10;
    l4_putLong(state, READER, tab == GOLD_TAB ? READ_GOLD : tab == WINNING_TAB ? READ_WINNING : READ_CITIES);
    for (int turn = 1; turn < l4_word(state, TURNS); ++turn)
        for (int side = 0; side < 8; ++side) {
            int value = l4_word(values(state, turns, turn), 2 * side);
            if (value > top) top = value;
        }
    return top;
}

static void draw_numbers(const uint8_t *layout, const uint8_t *state, int top, uint8_t *work)
{
    int16_t x = l4_word(layout, LEFT), y = l4_word(layout, TOP), width = l4_word(layout, WIDTH);
    int16_t bottom = y + l4_word(layout, HEIGHT);
    sprintf((char *)work, "%d", top);
    W2C_CALL(w2c_l4TextRightOwn)(x - 8, bottom - 8, layout + ZERO_TEXT);
    W2C_CALL(w2c_l4TextRightOwn)(x - 8, y - 6, work);
    sprintf((char *)work, "%d", l4_word(state, TURNS) - 1);
    W2C_CALL(w2c_l4TextCentredOwn)(x, bottom + 8, layout + ONE_TEXT);
    W2C_CALL(w2c_l4TextRightOwn)(x + width + 8, bottom + 8, work);
    W2C_CALL(w2c_l4TextCentredOwn)(x + width / 2, bottom + 8, layout + TURNS_TEXT);
}

void w2c_plotHistoryGraphLines(const uint8_t *layout, uint8_t *state, const uint8_t *turns, const uint8_t *scenario,
    uint8_t *work)
{
    int bottom = l4_word(layout, TOP) + l4_word(layout, HEIGHT);
    int16_t last_x = l4_word(layout, LEFT) + 1, last_y[8];
    int top = scale_top(l4_word(layout, OPEN_TAB), state, turns);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4Pen)(0);
    draw_axes(layout, 1);
    W2C_CALL(w2c_l4Pen)(15);
    draw_axes(layout, 0);
    draw_numbers(layout, state, top, work);
    for (int side = 7; side >= 0; --side) last_y[side] = (int16_t)(bottom - 2);
    for (int turn = 1; turn < l4_word(state, TURNS); ++turn) {
        int16_t x = turn_x(layout, state, turn);
        for (int side = 0; side < 8; ++side) {
            float share = (float)((double)l4_word(values(state, turns, turn), 2 * side) / top);
            int16_t y = (int16_t)(bottom - 1 - (int)(l4_word(layout, HEIGHT) * (double)share));
            W2C_CALL(w2c_l4Pen)(l4_word(scenario, SCN_INK + 2 * side));
            W2C_CALL(w2c_l4Segment)(last_x, last_y[side], x, y, 0);
            last_y[side] = y;
        }
        last_x = x;
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 16);
}

void w2c_setHistoryDialogLooks(const uint8_t *layout, const uint8_t *state)
{
    int tab = l4_word(layout, OPEN_TAB), turn = l4_word(state, TURN);
    for (int16_t i = 0; i < 4; ++i) W2C_CALL(w2c_l4SetLook)(0x160 + i, tab != i);
    W2C_CALL(w2c_l4SetLook)(0x165, turn == 1 ? 2 : 1);
    W2C_CALL(w2c_l4SetLook)(0x166, turn == l4_word(state, TURNS) - 1 ? 2 : 1);
    if (tab == EVENT_TAB) {
        W2C_CALL(w2c_l4DisableArea)(10);
        W2C_CALL(w2c_l4EnableArea)(11);
    } else {
        W2C_CALL(w2c_l4EnableArea)(10);
        W2C_CALL(w2c_l4DisableArea)(11);
    }
    W2C_CALL(w2c_l4SetLook)(0x164, 1);
}

void w2c_switchHistoryTab(int16_t tab, uint8_t *open_tab)
{
    l4_put(open_tab, 0, tab);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawHistory)(1, 1);
    W2C_CALL(w2c_l4HistoryLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_inspectHistoryTurnAtCursor(int16_t step, const uint8_t *layout, uint8_t *state, uint8_t *work)
{
    int events = l4_word(layout, OPEN_TAB) == EVENT_TAB;
    if (step) l4_put(state, TURN, l4_word(state, TURN) + step);
    else {
        const uint8_t *area = events ? layout + BAR : layout + LEFT;
        W2C_CALL(w2c_l4MouseAt)(work);
        float share = (float)((double)(l4_word(work, 0) - l4_word(area, 0)) / l4_word(area, 4));
        int16_t turn = (int16_t)((int)((l4_word(state, TURNS) - 1) * (double)share) + 1);
        memset(work, 0, 4);
        if (turn == l4_word(state, TURN)) return;
        l4_put(state, TURN, turn);
    }
    if (!events) draw_marker(state, -1);
    W2C_CALL(w2c_l4DrawHistory)(0, 1);
    W2C_CALL(w2c_l4HistoryLooks)();
}

void w2c_closeHistoryDialog(void)
{
    W2C_CALL(w2c_l4FreeHistory)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}

static void fill_bar(int16_t colour, uint64_t area)
{
    W2C_CALL(w2c_l4Pen)(colour);
    W2C_CALL(w2c_l4Fill)(&area);
}

void w2c_drawHistoryScrollbar(int16_t frame, const uint8_t *layout, const uint8_t *state, const uint8_t *scenario)
{
    const uint8_t *edge = layout + BAR_FRAME, *bar = layout + BAR;
    int side = l4_word(scenario, SCN_SIDE), x = l4_word(bar, 0), y = l4_word(bar, 2), width = l4_word(bar, 4);
    int filled = l4_word(state, TURN) * width / (l4_word(state, TURNS) - 1);
    for (int i = 0; frame && i < 3; ++i) {
        uint64_t area = l4_rect(l4_word(edge, 0) + i, l4_word(edge, 2) + i, l4_word(edge, 4) - 2 * i,
            l4_word(edge, 6) - 2 * i);
        if (i < 2) {
            W2C_CALL(w2c_l4Box)(&area, 4, 2);
            continue;
        }
        W2C_CALL(w2c_l4Pen)(0);
        W2C_CALL(w2c_l4Frame)(&area);
    }
    if (filled > width) filled = width;
    fill_bar(l4_word(scenario, SCN_INK + 2 * side), l4_rect(x, y, filled, l4_word(bar, 6)));
    if (filled < width - 8)
        fill_bar(l4_word(scenario, SCN_EDGE + 2 * side), l4_rect(x + filled, y, width - filled, l4_word(bar, 6)));
}
