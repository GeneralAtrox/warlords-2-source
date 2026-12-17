#include "dlane22_f.h"

/* Clicks on the main map screen (Deluxe 2.2.4, segment 91a2): the tactical map (9 x 9 squares of 40 pixels from
   (16, 30)), the overview map (one pixel in two from (400, 30)), the army list and the army panel. */

enum { EVENT_TYPE = 0, EVENT_CLICKS = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { EVENT_PRESS = 0xb, EVENT_HELP = 0x12, DOUBLE_CLICK = 2 };
enum { SQUARE = 0x28, MAP_X = 0x10, MAP_Y = 0x1e, MAP_LAST = 8, DOUBLE_TICKS = 5 };
enum { OVERVIEW_X = 0x190, OVERVIEW_WIDTH = 0x70, OVERVIEW_HEIGHT = 0x9c, CITY_RANGE = 0xe };
enum { LAST_X = 0, LAST_Y = 2, LAST_TICKS = 4, SHIFT_KEYS = 8 };
enum { LIST_SLOTS = 8, LIST_LEFT = 0x1f, LIST_RIGHT = 0x34, HELP_TOPIC = 0x6f };
enum { LIST_GROUPS = 0, LIST_MARKS = 0x30, LIST_IDS = 0x38 };

static int32_t rd32(const uint8_t *block, unsigned at)
{
    return (int32_t)((uint32_t)(uint16_t)l22f_rd16(block, at) | (uint32_t)(uint16_t)l22f_rd16(block, at + 2) << 16);
}

static int32_t click_clicks(const int16_t *event)
{
    return (int32_t)((uint32_t)(uint16_t)event[EVENT_CLICKS] | (uint32_t)(uint16_t)event[EVENT_CLICKS + 1] << 16);
}

/* A map square from a pixel, 0 when left of or above the map, at most the ninth square. */
static int16_t map_square(int16_t pixel, int16_t origin)
{
    int16_t square = (int16_t)((int16_t)(pixel - origin) / SQUARE);
    if (square < 0)
        square = 0;
    return square < MAP_LAST ? square : MAP_LAST;
}

/* 2.2.4 91a2:0e53: a click on the tactical map: the square under it (plus the view origin) goes to
   643e:0034 on a press or help event, with whether it repeats the last click on that square within 5 ticks.
   The last square and time are kept at ds:0x1e4d. */
void w2d_clickTacticalMap(const int16_t *event, uint8_t *last, const uint8_t *game)
{
    const int16_t x = (int16_t)(map_square(event[EVENT_X], MAP_X) + l22f_rd16(game, L22F_VIEW_X));
    const int16_t y = (int16_t)(map_square(event[EVENT_Y], MAP_Y) + l22f_rd16(game, L22F_VIEW_Y));
    const uint32_t now = W2D_CALL(w2d_l22_f_timerTicks)();
    const uint8_t repeat = x == l22f_rd16(last, LAST_X) && y == l22f_rd16(last, LAST_Y) &&
        (int32_t)((uint32_t)rd32(last, LAST_TICKS) + DOUBLE_TICKS) > (int32_t)now;
    l22f_wr16(last, LAST_X, x);
    l22f_wr16(last, LAST_Y, y);
    l22f_wr16(last, LAST_TICKS, (int16_t)now);
    l22f_wr16(last, LAST_TICKS + 2, (int16_t)(now >> 16));
    if (event[EVENT_TYPE] == EVENT_PRESS || event[EVENT_TYPE] == EVENT_HELP)
        W2D_CALL(w2d_l22_f_clickSquare)(x, y, (const uint8_t *)event, repeat);
}

/* An overview pixel, halved toward zero, kept within 0..limit. */
static int16_t overview_point(int16_t pixel, int16_t origin, int16_t limit)
{
    int16_t point = (int16_t)((int16_t)(pixel - origin) / 2);
    if (point < 0)
        point = 0;
    return point < limit ? point : limit;
}

/* 2.2.4 91a2:0f52: a click on the overview map. A double click shows the nearest city's tile popup when the
   point has been seen; a shift click (ds:0x1e49 set) sends the selected group there and centres the map when it
   is already their order; any other click centres the map there. */
void w2d_clickOverviewMap(const int16_t *event, uint8_t *mode, const uint8_t *keyboard, const uint8_t *selected,
    const uint8_t *armies)
{
    const int16_t x = overview_point(event[EVENT_X], OVERVIEW_X, OVERVIEW_WIDTH);
    const int16_t y = overview_point(event[EVENT_Y], MAP_Y, OVERVIEW_HEIGHT);
    if (click_clicks(event) == DOUBLE_CLICK) {
        const int16_t city = W2D_CALL(w2d_l22_f_nearestCity)(x, y, CITY_RANGE, 1);
        if (W2D_CALL(w2d_l22_f_visible)(1, x, y)) {
            W2D_CALL(w2d_l22_f_floatingPopup)(event[EVENT_X], event[EVENT_Y], 0);
            W2D_CALL(w2d_l22_f_cityTilePopup)(city);
        }
        return;
    }
    if (keyboard[0] & SHIFT_KEYS) {
        *mode = 1;
        W2D_CALL(w2d_l22_f_groupPath)(0, 0, x, y);
        const uint8_t *army = l22f_army(selected, armies);
        if (!army || l22f_rd16(army, L22F_ORDER_X) != x || l22f_rd16(army, L22F_ORDER_Y) != y)
            return;
    }
    W2D_CALL(w2d_l22_f_centre)(x, y);
    W2D_CALL(w2d_l22_f_drawMap)();
}

/* 2.2.4 91a2:149e: a click on the army list (x picks one of 8 slots 40 pixels wide from 31): with select set, marks
   every army of the slot's group (ds:0x9986, by ds:0x9956 group words) and redraws the panel; else opens help
   topic 0x6f for the point. Only while an army is selected, within ds:0x2ab2 slots, and on a slot in use
   (ds:0x998e not -1). */
void w2d_clickArmyList(int16_t x, int16_t y, int16_t select, const uint8_t *selected, const int16_t *count,
    uint8_t *list)
{
    int16_t slot = -1;
    for (int16_t i = 0; i < LIST_SLOTS; ++i) {
        if (!(l22f_rd16(selected, 0) | l22f_rd16(selected, 2)) || i >= *count)
            continue;
        if (l22f_rd16(list, LIST_IDS + 2 * i) == -1)
            continue;
        if ((int16_t)(i * SQUARE + LIST_LEFT) <= x && (int16_t)(i * SQUARE + LIST_RIGHT) > x) {
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return;
    if (!(uint8_t)select) {
        W2D_CALL(w2d_l22_f_openHelp)(-1, HELP_TOPIC, x, y);
        return;
    }
    const int16_t group = l22f_rd16(list, LIST_GROUPS + 2 * slot);
    for (int16_t i = 0; i < *count; ++i)
        list[LIST_MARKS + i] = l22f_rd16(list, LIST_GROUPS + 2 * i) == group;
    W2D_CALL(w2d_l22_f_panelPick)(0);
    W2D_CALL(w2d_l22_f_panelShow)(0);
    W2D_CALL(w2d_l22_f_drawPanel)();
    W2D_CALL(w2d_l22_f_notifyView)();
}

/* 2.2.4 91a2:155b: a click on the army panel on a human side's turn, with an army selected and at least two in
   the list: the next army in the panel (aeed:0f6c) when aeed:08bb allows it, else the panel's cycle (aeed:0f27). */
void w2d_clickArmyPanel(const uint8_t *game, const uint8_t *selected, const int16_t *count)
{
    if (l22f_level(game))
        return;
    if (!(l22f_rd16(selected, 0) | l22f_rd16(selected, 2)) || *count < 2)
        return;
    if (W2D_CALL(w2d_l22_f_panelHas)())
        W2D_CALL(w2d_l22_f_panelNext)();
    else
        W2D_CALL(w2d_l22_f_panelCycle)();
}
