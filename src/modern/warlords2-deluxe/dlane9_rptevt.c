#include "dlane9_local.h"

#define RPTEVT_HANDLER(offset) L9_FAR(0x436f, offset)
enum { DIALOG_RPTEVT = 0x35 };
enum { SHOWN, COUNT };                            /* page: the hero shown and how many there are */
enum { NOWHERE = -10, SITE_SIZE = 31, PAGE_OF = 0x1256, LIST_ENTRY = 0x125f };

void w2d_openRptevt(void)
{
    if (!W2D_CALL(w2d_l9_loadHistory)()) return;
    W2D_CALL(w2d_l9_openDialog)(DIALOG_RPTEVT, RPTEVT_HANDLER(0x34), RPTEVT_HANDLER(0x39), RPTEVT_HANDLER(0x25),
        RPTEVT_HANDLER(0x2a), RPTEVT_HANDLER(0x2f));
    W2D_CALL(w2d_l9_listWidth)(1, 0x50);
    W2D_CALL(w2d_l9_countEventHeroes)();
    W2D_CALL(w2d_l9_drawRptevt)();
    W2D_CALL(w2d_l9_notifyView)();
}

void w2d_rptevtLegal(const int16_t *page)
{
    W2D_CALL(w2d_l9_setButton)(1, BUTTON_UP);
    W2D_CALL(w2d_l9_setButton)(2, page[COUNT] > 1 ? BUTTON_UP : BUTTON_OFF);
    W2D_CALL(w2d_l9_setButton)(3, page[COUNT] > 1 ? BUTTON_UP : BUTTON_OFF);
    W2D_CALL(w2d_l9_refresh)();
}

int16_t w2d_rptevtEvent(const int16_t *event, int16_t *page)
{
    const int32_t message = l9_long(event, EVENT_MESSAGE);
    if (event[EVENT_TYPE] == EVENT_KEY && message == KEY_CAPTURE) W2D_CALL(w2d_l9_screenCapture)();
    if (event[EVENT_TYPE] != EVENT_BUTTON) return 0;
    if (message == 1) {
        W2D_CALL(w2d_l9_closeDialog)();
        W2D_CALL(w2d_l9_redrawMain)(1, 1, 1);
        return 0;
    }
    if (message == 2) {
        if (--page[SHOWN] < 0) page[SHOWN] = (int16_t)(page[COUNT] - 1);
    } else if (message == 3) {
        if (++page[SHOWN] >= page[COUNT]) page[SHOWN] = 0;
    } else {
        return 0;
    }
    W2D_CALL(w2d_l9_drawRptevt)();
    W2D_CALL(w2d_l9_notifyView)();
    return 0;
}

void w2d_rptevtCursor(void)
{
    W2D_CALL(w2d_l9_setCursor)(CURSOR_POINTER);
}

void w2d_rptevtPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED) W2D_CALL(w2d_l9_dropShadow)(DIALOG_RPTEVT);
    if (phase == PHASE_CLOSED) W2D_CALL(w2d_l9_freeHistory)();
    if (phase == PHASE_ON_TOP) W2D_CALL(w2d_l9_notifyView)();
}

void w2d_rptevtDraw(void)
{
}

/* Copies a side's event number `index` of a turn and returns how many it had. */
int16_t w2d_sideEvent(int16_t turn, int16_t side, int16_t index, uint8_t *event, const uint8_t *history,
    const int16_t *cities)
{
    const uint8_t *events = w2d_getEventHistory(turn, (uint8_t *)history, cities);
    int16_t found = 0;
    for (int16_t i = 0; i < l9_word(events, 0); i++) {
        const uint8_t *one = events + 2 + i * TURN_EVENT_SIZE;
        if ((int8_t)one[EVENT_SIDE] != side) continue;
        if (found++ == index) memcpy(event, one, TURN_EVENT_SIZE);
    }
    return found;
}

/* Counts the side's heroes by the events that gave it one, and starts at the current hero's. Without a current
 * hero, it starts at the first. hero is the current hero's army, or NULL. */
void w2d_countEventHeroes(const uint8_t *watching, const uint8_t *hero, const uint8_t *heroNames, const int16_t *side,
    int16_t *page, const uint8_t *history, const int16_t *cities)
{
    char name[HERO_SIZE] = "";
    uint8_t event[TURN_EVENT_SIZE] = {0};
    int16_t total = 0, chosen = 0;
    if (*watching && hero) strcpy(name, (const char *)heroNames + (int8_t)hero[10] * HERO_SIZE);
    const int16_t last = (int16_t)(W2D_CALL(w2d_l9_turn)() - 1);
    for (int16_t turn = 1; turn <= last; turn++) {
        const int16_t count = w2d_sideEvent(turn, *side, 0, event, history, cities);
        for (int16_t i = 0; i < count; i++) {
            if (i > 0) w2d_sideEvent(turn, *side, i, event, history, cities);
            if (event[EVENT_KIND] != EVENT_NEW_HERO) continue;
            if (!chosen && (!name[0] || !strcmp(name, (const char *)event + EVENT_NAME))) {
                chosen = 1;
                page[SHOWN] = total;
            }
            total++;
        }
    }
    page[COUNT] = total;
}

/* The name of the side's hero number `index`, or "". */
void w2d_eventHeroName(int16_t index, uint8_t *name, const int16_t *side, const uint8_t *history, const int16_t *cities)
{
    uint8_t event[TURN_EVENT_SIZE] = {0};
    int16_t passed = 0;
    name[0] = 0;
    const int16_t last = (int16_t)(W2D_CALL(w2d_l9_turn)() - 1);
    for (int16_t turn = 1; turn <= last; turn++) {
        const int16_t count = w2d_sideEvent(turn, *side, 0, event, history, cities);
        for (int16_t i = 0; i < count; i++) {
            if (i > 0) w2d_sideEvent(turn, *side, i, event, history, cities);
            if (event[EVENT_KIND] != EVENT_NEW_HERO) continue;
            if (passed++ == index) {
                strcpy((char *)name, (const char *)event + EVENT_NAME);
                return;
            }
        }
    }
}

/* Where an event happened and how the map shows it. An event with no colour is only listed. */
typedef struct { int16_t x, y, color; uint8_t listed, starts; } event_place;

static event_place place_of(const uint8_t *event, const uint8_t *cities, const uint8_t *sites)
{
    const int16_t a = l9_word(event, EVENT_A), b = l9_word(event, EVENT_B);
    event_place place = {0, 0, 0, 1, 0};
    switch (event[EVENT_KIND]) {
    case EVENT_NEW_HERO:
        place.x = l9_word(cities, a * CITY_SIZE + CITY_X);
        place.y = l9_word(cities, a * CITY_SIZE + CITY_Y);
        place.color = 0x3c;
        place.starts = 1;
        break;
    case 1:
        place.x = (uint8_t)b;
        place.y = (uint8_t)(b >> 8);
        place.color = 0x35;
        break;
    case 2: case 3:
        place.x = a;
        place.y = b;
        place.color = 0xff;
        break;
    case 5:
        place.x = l9_word(cities, b * CITY_SIZE + CITY_X);
        place.y = l9_word(cities, b * CITY_SIZE + CITY_Y);
        place.color = 0xff;
        break;
    case 6:
        place.x = l9_word(sites, b * SITE_SIZE);
        place.y = l9_word(sites, b * SITE_SIZE + 2);
        place.color = 0xff;
        break;
    case EVENT_NEW_LEVEL:
        break;
    default:
        place.listed = 0;
    }
    return place;
}

static int is_far(int16_t from, int16_t to)
{
    const int16_t apart = (int16_t)(to - from);
    return apart > 4 || apart < -4;
}

/* Draws one hero's life: a mark wherever something happened, a line from each to the next, and the list of them.
 * name is the hero's, from w2d_eventHeroName; eventName and line are the original's scratch texts. */
void w2d_drawRptevt(const int16_t *page, uint8_t *name, const int16_t *side, const uint8_t *cities,
    const uint8_t *sites, const uint8_t *history, const int16_t *cityCount, uint8_t *event, uint8_t *line)
{
    int marked = 0;
    int16_t lastX = NOWHERE, lastY = NOWHERE;
    W2D_CALL(w2d_l9_drawStrategicMap)(0, 1, 0, 0);
    w2d_eventHeroName(page[SHOWN], name, side, history, cityCount);
    W2D_CALL(w2d_l9_setLine)(1, name);
    W2D_CALL(w2d_l9_formatPage)(2, L9_DATA(PAGE_OF), (int16_t)(page[SHOWN] + 1), page[COUNT]);
    W2D_CALL(w2d_l9_listReset)(1);
    const int16_t last = (int16_t)(W2D_CALL(w2d_l9_turn)() - 1);
    for (int16_t turn = 1; turn <= last; turn++) {
        const int16_t count = w2d_sideEvent(turn, *side, 0, event, history, cityCount);
        for (int16_t i = 0; i < count; i++) {
            if (i > 0) w2d_sideEvent(turn, *side, i, event, history, cityCount);
            if (strcmp((const char *)event + EVENT_NAME, (const char *)name)) continue;
            const event_place place = place_of(event, cities, sites);
            if (place.color) {
                const int moved = is_far(lastX, place.x) || is_far(lastY, place.y);
                if (moved && marked && !place.starts) w2d_drawEventRoute(lastX, lastY, place.x, place.y);
                if (moved) {
                    w2d_drawEventMark(place.x, place.y, place.color);
                    lastX = place.x;
                    lastY = place.y;
                }
                marked = 1;
            }
            if (!place.listed) continue;
            W2D_CALL(w2d_l9_sprintfEntry)(line, L9_DATA(LIST_ENTRY), turn, W2D_CALL(w2d_l9_eventText)(event[EVENT_KIND],
                l9_word(event, EVENT_A), l9_word(event, EVENT_B), event + EVENT_NAME));
            W2D_CALL(w2d_l9_listAppend)(1, line);
        }
    }
    W2D_CALL(w2d_l9_listFinish)(1, 0);
    W2D_CALL(w2d_l9_listSelect)(1, -1);
    W2D_CALL(w2d_l9_refresh)();
}

/* Map square to screen, kept inside the strategic map. */
static int16_t on_map(int16_t square, int16_t start, int16_t end)
{
    const int16_t at = (int16_t)(2 * square + start);
    return at < 0x14 ? 0x14 : at > end ? end : at;
}

/* Joins two places with a white line over its shadow. */
void w2d_drawEventRoute(int16_t x, int16_t y, int16_t toX, int16_t toY)
{
    const int16_t left = on_map(x, 0x14, 0xee), top = on_map(y, 0x14, 0x146);
    const int16_t right = on_map(toX, 0x14, 0xee), bottom = on_map(toY, 0x14, 0x146);
    W2D_CALL(w2d_l9_setColor)(1);
    W2D_CALL(w2d_l9_line)(left, (int16_t)(top + 1), right, (int16_t)(bottom + 1));
    W2D_CALL(w2d_l9_setColor)(0xff);
    W2D_CALL(w2d_l9_line)(left, top, right, bottom);
}

void w2d_drawEventMark(int16_t x, int16_t y, int16_t color)
{
    const int16_t left = on_map(x, 0x12, 0xee), top = on_map(y, 0x12, 0x146);
    W2D_CALL(w2d_l9_setColor)(1);
    W2D_CALL(w2d_l9_box)(left, top, (int16_t)(left + 5), (int16_t)(top + 5));
    W2D_CALL(w2d_l9_setColor)(color);
    W2D_CALL(w2d_l9_fill)((int16_t)(left + 1), (int16_t)(top + 1), (int16_t)(left + 4), (int16_t)(top + 4));
}
