#include "dlane9_local.h"

#define FRPT_HANDLER(offset) L9_FAR(0x43c7, offset)
enum { DIALOG_FRPT = 0x34, VIEW_FRPT_MAP = 0x37 };
/* A fight report: in use, the defender won, a defending hero, sides, eight attackers, place, losses, name. */
enum {
    REPORTS = 256, REPORT_SIZE = 50, USED = 0, DEFENDER_WON = 1, HERO_FOUGHT = 2, DEFENDER = 4, REPORT_X = 0x16,
    REPORT_Y = 0x18
};
enum { FILTER_ALL, FILTER_VICTORIES, FILTER_DEFEATS, FILTER_HEROES, FILTERS = 5 };
enum { SHOWN, COUNT, ORDINAL };                   /* page: the report shown, how many there are, which one it is */

static const uint8_t *report_of(const uint8_t *reports, int16_t index, int16_t side)
{
    const uint8_t *report = reports + index * REPORT_SIZE;
    return report[USED] && (int8_t)report[DEFENDER] == side ? report : NULL;
}

void w2d_openFrpt(const int16_t *page)
{
    if (!W2D_CALL(w2d_l9_initFrpt)()) return;
    if (page[SHOWN] < 0) W2D_CALL(w2d_l9_firstFrpt)();
    if (W2D_CALL(w2d_l9_viewId)() != VIEW_FRPT_MAP)
        W2D_CALL(w2d_l9_openDialog)(DIALOG_FRPT, FRPT_HANDLER(0x4d), FRPT_HANDLER(0x52), FRPT_HANDLER(0x3e),
            FRPT_HANDLER(0x43), FRPT_HANDLER(0x48));
    W2D_CALL(w2d_l9_drawFrpt)();
    W2D_CALL(w2d_l9_notifyView)();
}

/* Buttons 4 to 8 choose which fights interrupt a player. They only count while reports pop up by themselves. */
void w2d_frptLegal(const uint8_t *popups, const int8_t *filter, const int16_t *page)
{
    W2D_CALL(w2d_l9_setButton)(1, BUTTON_UP);
    for (int16_t i = 0; i < FILTERS; i++)
        W2D_CALL(w2d_l9_setButton)((int16_t)(i + 4), !*popups ? BUTTON_OFF : *filter == i ? BUTTON_HELD : BUTTON_UP);
    const int several = page[SHOWN] >= 0 && page[COUNT] > 1;
    W2D_CALL(w2d_l9_setButton)(3, several ? BUTTON_UP : BUTTON_OFF);
    W2D_CALL(w2d_l9_setButton)(2, several ? BUTTON_UP : BUTTON_OFF);
    if (several) W2D_CALL(w2d_l9_enableArea)(1);
    else W2D_CALL(w2d_l9_disableArea)(1);
    W2D_CALL(w2d_l9_refresh)();
}

static void show_ordinal(int16_t *page)
{
    page[SHOWN] = W2D_CALL(w2d_l9_frptAt)(page[ORDINAL]);
    W2D_CALL(w2d_l9_drawFrpt)();
    W2D_CALL(w2d_l9_notifyView)();
}

static void press_button(int32_t button, int16_t *page, int8_t *filter)
{
    switch (button) {
    case 1:
        W2D_CALL(w2d_l9_closeDialog)();
        break;
    case 2:
        if (++page[ORDINAL] >= page[COUNT]) page[ORDINAL] = 0;
        show_ordinal(page);
        break;
    case 3:
        if (--page[ORDINAL] < 0) page[ORDINAL] = (int16_t)(page[COUNT] - 1);
        show_ordinal(page);
        break;
    case 4: case 5: case 6: case 7: case 8:
        *filter = (int8_t)(button - 4);
        W2D_CALL(w2d_l9_notifyView)();
        break;
    }
}

/* A click on the map picks the closest fight. The map has two pixels a square and starts at 20, 20. */
int16_t w2d_frptEvent(const int16_t *event, int16_t *page, int8_t *filter)
{
    const int32_t message = l9_long(event, EVENT_MESSAGE);
    if (event[EVENT_TYPE] == EVENT_KEY && message == KEY_CAPTURE) W2D_CALL(w2d_l9_screenCapture)();
    if (event[EVENT_TYPE] == EVENT_BUTTON) press_button(message, page, filter);
    if (event[EVENT_TYPE] == EVENT_PAD_DOWN && message == 1) {
        page[SHOWN] = W2D_CALL(w2d_l9_findClosestFight)((int16_t)((int16_t)(event[EVENT_X] - 20) / 2),
            (int16_t)((int16_t)(event[EVENT_Y] - 20) / 2));
        W2D_CALL(w2d_l9_drawFrpt)();
        W2D_CALL(w2d_l9_notifyView)();
    }
    return 0;
}

void w2d_frptCursor(void)
{
    W2D_CALL(w2d_l9_setCursor)(CURSOR_POINTER);
}

void w2d_frptPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED) W2D_CALL(w2d_l9_dropShadow)(DIALOG_FRPT);
    if (phase == PHASE_ON_TOP) {
        W2D_CALL(w2d_l9_drawFrpt)();
        W2D_CALL(w2d_l9_notifyView)();
    }
}

void w2d_frptDraw(void)
{
}

/* Picks the first report of the side whose turn it is, unless reports pop up by themselves. */
void w2d_selectFrpt(const uint8_t *popups, int16_t *page, const uint8_t *reports, const int16_t *side)
{
    if (*popups) return;
    page[SHOWN] = -1;
    for (int16_t i = 0; i < REPORTS; i++)
        if (report_of(reports, i, *side)) {
            page[SHOWN] = i;
            return;
        }
}

/* Forgets a side's reports, or everyone's below zero. The original then means to ask whether that side is a
 * person's, but its loop has left the index at 256: it reads 400h bytes past its eight levels, and so does this. */
void w2d_endTurnFrpt(int16_t side, uint8_t *reports, const uint8_t *popups, const uint8_t *watching,
    const int16_t *levels, const int16_t *current, int16_t *page)
{
    if (!W2D_CALL(w2d_l9_initFrpt)()) return;
    int i;
    for (i = 0; i < REPORTS; i++) {
        uint8_t *report = &reports[i * REPORT_SIZE];
        if (report[USED] && ((int8_t)report[DEFENDER] == side || side < 0)) memset(report, 0, REPORT_SIZE);
    }
    if (*popups && *watching && levels[i] == 0 && *current == side) page[SHOWN] = -1;
}

static int is_wanted(const uint8_t *report, int8_t filter)
{
    switch (filter) {
    case FILTER_ALL: return 1;
    case FILTER_VICTORIES: return report[DEFENDER_WON] != 0;
    case FILTER_DEFEATS: return report[DEFENDER_WON] == 0;
    case FILTER_HEROES: return report[HERO_FOUGHT] == 0;
    }
    return 0;
}

/* Files a report in the first free slot. A defender who sits at this computer sees it at once when the filter
 * wants it. players holds each side's computer at its first byte, 20 bytes a side. */
void w2d_updateFrpt(const uint8_t *report, uint8_t *reports, const uint8_t *popups, const uint8_t *watching,
    const int16_t *levels, const uint8_t *players, const int8_t *filter, int16_t *page)
{
    const int8_t side = (int8_t)report[DEFENDER];
    if (side < 0 || side >= SIDES || !W2D_CALL(w2d_l9_initFrpt)()) return;
    int16_t slot = 0;
    while (slot < REPORTS && reports[slot * REPORT_SIZE])
        slot++;
    if (slot == REPORTS) return;
    memcpy(&reports[slot * REPORT_SIZE], report, REPORT_SIZE);
    if (!*popups || levels[side] != 0) return;
    if (W2D_CALL(w2d_l9_commNumber)() != players[side * PLAYER_SIZE] || *watching) return;
    if (is_wanted(report, *filter)) {
        page[SHOWN] = slot;
        W2D_CALL(w2d_l9_openFrpt)();
    }
}

/* Makes the empty report table the first time it is needed. */
uint8_t w2d_initFrpt(uint8_t *ready, uint8_t **reports)
{
    if (*ready) return 1;
    *ready = 1;
    *reports = w2c_blockAlloc(0x4000);
    if (*reports == NULL) return 0;
    memset(*reports, 0, 0x4000);
    return 1;
}

void w2d_firstFrpt(const uint8_t *reports, const int16_t *side, int16_t *page)
{
    for (int16_t i = 0; i < REPORTS; i++)
        if (report_of(reports, i, *side)) {
            page[SHOWN] = i;
            return;
        }
}

/* The slot of a side's report number `ordinal`, or -1. */
int16_t w2d_frptAt(int16_t ordinal, const uint8_t *reports, const int16_t *side)
{
    int16_t passed = 0;
    for (int16_t i = 0; i < REPORTS; i++)
        if (report_of(reports, i, *side) && passed++ == ordinal) return i;
    return -1;
}

static int16_t distance(int16_t a, int16_t b)
{
    const int16_t apart = (int16_t)(a - b);
    return apart < 0 ? (int16_t)-apart : apart;
}

/* The side's fight closest to x, y, the latest of equals, or -1. */
int16_t w2d_findClosestFight(int16_t x, int16_t y, const uint8_t *reports, const int16_t *side)
{
    int16_t best = 10000, closest = -1;
    for (int16_t i = 0; i < REPORTS; i++) {
        const uint8_t *report = report_of(reports, i, *side);
        if (!report) continue;
        const int16_t apart = (int16_t)(distance(x, l9_word(report, REPORT_X))
            + distance(y, l9_word(report, REPORT_Y)));
        if (apart <= best) {
            best = apart;
            closest = i;
        }
    }
    return closest;
}

/* The report table's memory handle, for saved games. */
int16_t w2d_frptHandle(const int16_t *handle)
{
    return *handle;
}

/* The report table, made when it is missing. NULL when there is no memory. */
uint8_t *w2d_frptTable(uint8_t *reports)
{
    return W2D_CALL(w2d_l9_initFrpt)() ? reports : NULL;
}

/* The checker's form: the original returns the table's place in the EMS page frame. */
uint32_t w2d_frptTableBlock(uint8_t *reports)
{
    return w2d_frptTable(reports) == reports ? L9_FAR(0xf000, 0) : 0;
}
