#include "reports_chart_dialog.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

enum { ARMIES, CITIES, GOLD, PRODUCTION, WINNING };
/* layout, from ds:0xdf6 */
enum { OPEN_TAB = 0, HEADING = 2, SUBHEADING = 6, FOOT = 10, ZERO_AT = 14, HALF_AT = 18, FULL_AT = 22, BAR_Y = 26,
    BAR_PICTURE = 42, LONGEST = 0x4a, ZERO_TEXT = 0x53 };
enum { HIDDEN = 0, VALUE = 16 };
/* A picture record: handles of its planes, their addresses, how many, flags. */
enum { BAR_LEFT = 0x138, BAR_LENGTH = 240, CITY_LIST = 0x157d, CITY_BYTES = 65, ARMY_BYTES = 22 };

void w2c_openReportsDialog(int16_t tab, uint8_t *open_tab, uint8_t *menu_locked)
{
    l4_put(open_tab, 0, tab);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawReports)(1);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(7);
    W2C_CALL(w2c_l4ReportsLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

static void centred(const uint8_t *layout, int at, uint32_t text)
{
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, at), l4_word(layout, at + 2), text);
}

/* The map of a tab, then STRING group 0x4b + tab: one, or more than one. */
static void draw_tab(int tab, int16_t value, uint8_t *work)
{
    if (tab < ARMIES || tab > WINNING) return;
    W2C_CALL(w2c_l4DrawMap)(tab != PRODUCTION, 1, 0, 0);
    if (tab == ARMIES) W2C_CALL(w2c_l4MapSides)(0, 0, -1, -1, 0, 1);
    if (tab == PRODUCTION) W2C_CALL(w2c_l4MapCities)(0, 0, -1);
    if (tab == ARMIES || tab == PRODUCTION) W2C_CALL(w2c_l4ShowMap)(0, 0);
    if (tab == GOLD) {
        W2C_CALL(w2c_l4RecalcIncome)();
        W2C_CALL(w2c_l4ComputeUpkeep)();
    }
    int16_t which = (int16_t)(tab == WINNING ? value : tab == PRODUCTION ? value == 1 : tab != GOLD && value != 1);
    W2C_CALL(w2c_l4FormatCount)(work, W2C_CALL(w2c_l4Text)((int16_t)(0x4b + tab), which), value);
}

void w2c_drawReportsDialog(int16_t whole, uint8_t *menu_locked, const uint8_t *layout, const uint8_t *scenario,
    uint8_t *work)
{
    int16_t tab = l4_word(layout, OPEN_TAB), side = l4_word(scenario, SCN_SIDE);
    if (whole && l4_word(menu_locked, 0)) {
        W2C_CALL(w2c_l4RestoreRect)(0, 0, 0, 0x110);
        W2C_CALL(w2c_l4RestoreRect)(0, 0x58, 0, 0x1e);
    } else if (whole) {
        l4_put(menu_locked, 0, 1);
        W2C_CALL(w2c_l4DialogOpen)(2);
    }
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    centred(layout, HEADING, W2C_CALL(w2c_l4Text)(0x49, tab));
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    centred(layout, SUBHEADING, W2C_CALL(w2c_l4Text)(0x4a, tab));
    int16_t value = W2C_CALL(w2c_l4RankReport)();
    W2C_CALL(w2c_l4DrawChart)();
    W2C_CALL(w2c_l4Font)(2, l4_word(scenario, SCN_INK + 2 * side), l4_word(scenario, SCN_EDGE + 2 * side), 3);
    draw_tab(tab, value, work);
    W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, FOOT), l4_word(layout, FOOT + 2), work);
    memset(work, 0, 80);
}

void w2c_setReportsDialogLooks(const uint8_t *open_tab)
{
    static const int16_t scroll[4] = {0xd0, 0xce, 0xcf, 0xd1};
    int tab = l4_word(open_tab, 0);
    for (int16_t i = 0; i < 5; ++i) W2C_CALL(w2c_l4SetLook)(0xda + i, tab != i);
    if (tab == PRODUCTION) W2C_CALL(w2c_l4ScrollLooks)();
    else
        for (int i = 0; i < 4; ++i) W2C_CALL(w2c_l4Hide)(scroll[i]);
    W2C_CALL(w2c_l4SetLook)(0xdf, 1);
}

void w2c_switchReportsTab(int16_t tab)
{
    W2C_CALL(w2c_l4OpenReports)(tab);
}

void w2c_closeReportsDialog(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}

static void set_longest(uint8_t *layout, const uint8_t *ranks)
{
    int longest = l4_word(layout, LONGEST);
    for (int side = 0; side < 8; ++side) {
        int value = l4_word(ranks, VALUE + 2 * side);
        if (value > longest) longest = value;
    }
    l4_put(layout, LONGEST, longest);
}

static void count_armies(uint8_t *ranks, const uint8_t *scenario, const uint8_t *armies)
{
    for (int i = l4_word(scenario, 0x181) - 1; i >= 0; --i) {
        int owner = (int8_t)armies[ARMY_BYTES * i + 5];
        if (owner >= 0 && owner < 8) l4_put(ranks, VALUE + 2 * owner, l4_word(ranks, VALUE + 2 * owner) + 1);
    }
}

static int own_gold(const uint8_t *scenario, int side)
{
    return l4_word(scenario, 0x185 + 20 * side);
}

/* Winning: gold, five times the armies' upkeep, income and each city's worth, in thirtieths, 1 to 500. */
static int standing(const uint8_t *scenario, const uint8_t *totals, int side)
{
    int16_t cities = 0;
    for (int i = 0; i < l4_word(scenario, 0x157b); ++i) {
        const uint8_t *city = scenario + CITY_LIST + CITY_BYTES * i;
        if ((int8_t)city[21] == side) cities = (int16_t)(cities + (int8_t)city[20] * l4_word(city, 42));
    }
    int16_t sum = (int16_t)(own_gold(scenario, side) + l4_word(totals, 2 * side) * 5 + l4_word(totals, 16 + 2 * side) +
        cities);
    int value = sum / 30;
    return value > 500 ? 500 : value < 1 ? 1 : value;
}

static int16_t rank_winning(uint8_t *layout, uint8_t *ranks, const uint8_t *scenario, const uint8_t *totals)
{
    int own = l4_word(scenario, SCN_SIDE);
    int16_t place = 0;
    W2C_CALL(w2c_l4RecalcIncome)();
    W2C_CALL(w2c_l4ComputeUpkeep)();
    for (int side = 0; side < 8; ++side) l4_put(ranks, VALUE + 2 * side, standing(scenario, totals, side));
    for (int side = 0; side < 8; ++side)
        if (l4_word(ranks, VALUE + 2 * side) > l4_word(ranks, VALUE + 2 * own)) ++place;
    for (int side = 0; side < 8; ++side) l4_put(ranks, VALUE + 2 * side, l4_word(ranks, VALUE + 2 * side) / 5);
    l4_put(layout, LONGEST, 100);
    return place;
}

int16_t w2c_computeSideReportRankings(uint8_t *layout, uint8_t *ranks, const uint8_t *scenario, const uint8_t *armies,
    const uint8_t *totals)
{
    int tab = l4_word(layout, OPEN_TAB);
    l4_put(layout, LONGEST, 0);
    for (int side = 0; side < 8; ++side) {
        l4_put(ranks, HIDDEN + 2 * side, !l4_word(scenario, SCN_ACTIVE + 2 * side));
        l4_put(ranks, VALUE + 2 * side, 0);
    }
    W2C_CALL(w2c_l4CountCities)();
    if (tab == PRODUCTION) return W2C_CALL(w2c_l4ProducedCount)();
    if (tab == WINNING) return rank_winning(layout, ranks, scenario, totals);
    if (tab == ARMIES) count_armies(ranks, scenario, armies);
    else
        for (int side = 0; side < 8; ++side)
            l4_put(ranks, VALUE + 2 * side, tab == GOLD ? own_gold(scenario, side) : l4_word(totals, 32 + 2 * side));
    set_longest(layout, ranks);
    int longest = l4_word(layout, LONGEST);
    if (longest / 2 == (longest - 1) / 2 && longest) l4_put(layout, LONGEST, longest + 1);
    return l4_word(ranks, VALUE + 2 * l4_word(scenario, SCN_SIDE));
}

static void draw_bar(const uint8_t *layout, int side, int length, int16_t y)
{
    for (int x = 0; x <= length / 8 * 8; x += 8) {
        int width = length - x < 8 ? length - x : 8;
        uint64_t edge = l4_rect(BAR_LEFT - 1, y - 1, length + 2, 10);
        if (width) W2C_CALL(w2c_l4CopyRect)(0x312555cfu, l4_word(layout, BAR_PICTURE + 4 * side),
            l4_word(layout, BAR_PICTURE + 4 * side + 2), (int16_t)width, 8, L4_SCREEN, (int16_t)(BAR_LEFT + x), y);
        W2C_CALL(w2c_l4Box)(&edge, 0, 1);
    }
}

/* The scale under the bars, drawn twice for its shadow. */
static void draw_scale(int16_t shift)
{
    W2C_CALL(w2c_l4Rule)(BAR_LEFT - shift, 0xc4 - shift, BAR_LENGTH);
    for (int16_t i = 0; i < 5; ++i)
        W2C_CALL(w2c_l4Line)(BAR_LEFT - shift + 60 * i, (i & 1 ? 0xc0 : 0xbe) - shift, i & 1 ? 4 : 6);
}

void w2c_drawReportBarChart(const uint8_t *layout, uint8_t *ranks, uint8_t *picture, uint8_t *work)
{
    int longest = l4_word(layout, LONGEST);
    if (l4_word(layout, OPEN_TAB) == PRODUCTION) {
        W2C_CALL(w2c_l4FreeProduction)();
        return;
    }
    W2C_CALL(w2c_l4LoadPicture)(5);
    for (int i = 0; i < l4_planes(picture); ++i)
        l4_putLong(picture, L4_PLANE_AT + 4 * i, W2C_CALL(w2c_l4LockPlane)(l4_long(picture, L4_PLANE_HANDLES + 4 * i)));
    for (int side = 0; side < 8; ++side) {
        if (l4_word(ranks, HIDDEN + 2 * side)) continue;
        int length = 1;
        if (longest > 0) {
            if (l4_word(ranks, VALUE + 2 * side) < 0) l4_put(ranks, VALUE + 2 * side, 0);
            length = (int16_t)(l4_word(ranks, VALUE + 2 * side) * BAR_LENGTH / longest);
        }
        draw_bar(layout, side, length < 1 ? 1 : length, l4_word(layout, BAR_Y + 2 * side));
    }
    W2C_CALL(w2c_l4Pen)(1);
    draw_scale(0);
    W2C_CALL(w2c_l4Pen)(0);
    draw_scale(1);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    sprintf((char *)work, "%d", longest);
    W2C_CALL(w2c_l4TextRightOwn)(l4_word(layout, FULL_AT), l4_word(layout, FULL_AT + 2), work);
    sprintf((char *)work, "%d", longest / 2);
    W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, HALF_AT), l4_word(layout, HALF_AT + 2), work);
    W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, ZERO_AT), l4_word(layout, ZERO_AT + 2), layout + ZERO_TEXT);
    for (int i = 0; i < l4_planes(picture); ++i)
        W2C_CALL(w2c_l4MemUnlock)(l4_long(picture, L4_PLANE_HANDLES + 4 * i));
    memset(work, 0, 8);
}

void w2c_showReportsProductionTab(void)
{
    W2C_CALL(w2c_l4FreeProduction)();
}

void w2c_queryOverallWinningRanks(uint8_t *open_tab, uint8_t *standings, const uint8_t *ranks)
{
    l4_put(open_tab, 0, WINNING);
    W2C_CALL(w2c_l4RankReport)();
    memcpy(standings, ranks + VALUE, 16);
}
