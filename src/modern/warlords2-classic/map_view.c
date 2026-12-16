#include "map_view.h"
#include "lane7_calls.h"

enum { VIEW_TOP = 0x175, VIEW_LEFT = 0x177, VIEW_BOTTOM = 0x179, VIEW_RIGHT = 0x17b, VIEW_X = 0x17d, VIEW_Y = 0x17f,
    SHOW_PLAY = 0x159, HIDDEN_MAP = 0x124 };
enum { MAP_WIDTH = 112, MAP_HEIGHT = 156, HALF = 4, VIEW = 9, TILE = 40, AT_X = 16, AT_Y = 30, STRATEGIC_X = 400,
    ALL_HIDDEN = 14, EXPLORED = 0x20 };
#define WORKSPACE 0x31256795u

static int in_view(const uint8_t *scenario, int16_t x, int16_t y)
{
    return l4_word(scenario, VIEW_LEFT) <= x && l4_word(scenario, VIEW_RIGHT) >= x && l4_word(scenario, VIEW_TOP) <= y &&
           l4_word(scenario, VIEW_BOTTOM) >= y;
}

void w2c_redrawSingleTacticalSquare(int16_t x, int16_t y, const uint8_t *scenario, const uint8_t *hiding,
    const uint8_t *edges, const uint8_t *columns, const uint8_t *rows)
{
    if (!in_view(scenario, x, y) || !l4_word(scenario, SHOW_PLAY)) return;
    if (l4_word(hiding, 0)) {
        int16_t mask = W2C_CALL(w2c_l7HiddenMask)(l4_word(scenario, VIEW_X), l4_word(scenario, VIEW_Y), 0);
        if (edges[mask] == ALL_HIDDEN) return;
    }
    W2C_CALL(w2c_l7RedrawView)();
    uint16_t left = (uint16_t)l4_word(columns, 2 * (x - l4_word(scenario, VIEW_LEFT)));
    uint16_t top = (uint16_t)l4_word(rows, 2 * (y - l4_word(scenario, VIEW_TOP)));
    uint64_t square = left | (uint64_t)top << 16 | (uint64_t)TILE << 32 | (uint64_t)TILE << 48;
    W2C_CALL(w2c_l7ShowPart)(WORKSPACE, &square, left + AT_X, top + AT_Y);
}

/* The selected armies' place, or the middle of the view. */
static void looked_at(uint8_t *const *selected, const uint8_t *scenario, int16_t *x, int16_t *y)
{
    const uint8_t *place = *selected ? *selected : scenario + VIEW_X;
    *x = l4_word(place, 0);
    *y = l4_word(place, 2);
}

void w2c_centerTacticalOnSelectedOrCurrent(uint8_t **selected, const uint8_t *scenario)
{
    int16_t x, y;
    looked_at(selected, scenario, &x, &y);
    W2C_CALL(w2c_l7CentreView)(x, y);
}

void w2c_ensureSelectedArmyOnScreen(uint8_t **selected, const uint8_t *scenario)
{
    int16_t x, y;
    looked_at(selected, scenario, &x, &y);
    if (in_view(scenario, x, y)) W2C_CALL(w2c_l4DrawTactical)();
    else W2C_CALL(w2c_l7CentreView)(x, y);
}

static int16_t between(int16_t value, int16_t low, int16_t high)
{
    return value < low ? low : value > high ? high : value;
}

void w2c_centerTacticalViewportAt(int16_t x, int16_t y, uint8_t *scenario)
{
    x = between(x, HALF, MAP_WIDTH - 1 - HALF);
    y = between(y, HALF, MAP_HEIGHT - 1 - HALF);
    l4_put(scenario, VIEW_X, x);
    l4_put(scenario, VIEW_Y, y);
    l4_put(scenario, VIEW_TOP, y - HALF);
    l4_put(scenario, VIEW_LEFT, x - HALF);
    l4_put(scenario, VIEW_RIGHT, x + HALF);
    l4_put(scenario, VIEW_BOTTOM, y + HALF);
    W2C_CALL(w2c_l4DrawTactical)();
}

static void centre_moved(uint8_t *scenario, int x, int y)
{
    l4_put(scenario, VIEW_X, l4_word(scenario, VIEW_X) + x);
    l4_put(scenario, VIEW_Y, l4_word(scenario, VIEW_Y) + y);
    W2C_CALL(w2c_l7CentreView)(l4_word(scenario, VIEW_X), l4_word(scenario, VIEW_Y));
}

void w2c_scrollTacticalViewportByEdge(int16_t direction, uint8_t *scenario, const uint8_t *scrolling,
    const uint8_t *menu_locked, const uint8_t *popup_open, const uint8_t *dragging, const uint8_t *panning)
{
    static const int8_t step_x[8] = {0, 1, 1, 1, 0, -1, -1, -1}, step_y[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    if (!l4_word(scrolling, 0) || l4_word(menu_locked, 0) || l4_word(popup_open, 0) || l4_word(dragging, 0) ||
        l4_word(panning, 0))
        return;
    int known = direction >= 0 && direction < 8;
    centre_moved(scenario, known ? step_x[direction] : 0, known ? step_y[direction] : 0);
    W2C_CALL(w2c_l7OrderLooks)();
}

void w2c_stepTacticalViewportPage(int16_t direction, uint8_t *scenario)
{
    centre_moved(scenario, direction == 2 ? VIEW : direction == 6 ? -VIEW : 0,
        direction == 4 ? VIEW : direction == 0 ? -VIEW : 0);
}

static int shown(const uint8_t *cache, int16_t column, int16_t row)
{
    return cache[VIEW * column + row] != ALL_HIDDEN;
}

static int16_t map_square_seen(int16_t x, int16_t y, const uint8_t *scenario, const uint8_t *cache, const uint8_t *seen)
{
    if (in_view(scenario, x, y))
        return (int16_t)shown(cache, x - l4_word(scenario, VIEW_LEFT), y - l4_word(scenario, VIEW_TOP));
    return (seen[(uint16_t)(MAP_WIDTH * y + x)] & EXPLORED) != 0;
}

int16_t w2c_isFootprintVisibleToSide(int16_t mode, int16_t x, int16_t y, const uint8_t *scenario, const uint8_t *cache,
    const uint8_t *seen)
{
    if (!l4_word(scenario, HIDDEN_MAP)) return 1;
    switch (mode) {
    case 0: return (int16_t)shown(cache, x, y);
    case 1: return map_square_seen(x, y, scenario, cache, seen);
    case 2: return (int16_t)shown(cache, (x - AT_X) / TILE, (y - AT_Y) / TILE);
    case 3: return map_square_seen((x - STRATEGIC_X) / 2, (y - AT_Y) / 2, scenario, cache, seen);
    default: return 0;
    }
}
