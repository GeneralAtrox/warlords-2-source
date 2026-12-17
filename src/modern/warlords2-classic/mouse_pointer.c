#include "mouse_pointer.h"
#include "human_orders.h"
#include "image_bridge.h"
#include "new_world.h"

/* 216d:00b8: whether the point (x, y words) lies in the box (x, y, width, height words). */
W2C_CALLEE(int16_t, w2c_l9aPointInRect, (const uint8_t *rect, const uint8_t *point));
W2C_CALLEE_HOOK(int16_t, w2c_l9aPointInRect, (const uint8_t *rect, const uint8_t *point))

enum { WAITING = 0, PANNING = 4, STRATEGIC = 0, TACTICAL = 8, PANNED = 16, ALT_HELD = 8 };
enum { LEVELS = 0xd0, SIDE = 0x110, DIPLOMACY = 0x11c, HIDDEN_MAP = 0x124, ADVISOR = 0x12c, VIEW_TOP = 0x175,
       VIEW_LEFT = 0x177, CLASSES = 0x710, STANCES = 0x153b, MAP_X = 16, MAP_Y = 30, TILE = 40 };

/* The live turn the classifier reads, from the original's blocks. */
static const W2cTurn *turn_in(const uint8_t *scenario, const uint8_t *tiles, const uint8_t *seen,
    const uint8_t *costs, const uint8_t *status, const uint8_t *leader)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    image.move_costs = costs;
    image.move_cost_words = 12;
    image.hidden_map = scenario + HIDDEN_MAP;
    image.seen = seen;
    image.side = scenario + SIDE;
    image.tiles = tiles;
    image.classes = scenario + CLASSES;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeWords8(b->turn.levels, scenario + LEVELS);
    for (int i = 0; i < 64; ++i)
        b->diplomacy[i] = scenario[STANCES + i];
    W2cNewWorld *world = w2c_bridgeNewWorld(b, NULL, (uint8_t *)seen, NULL);
    world->diplomacy_enabled = w2c_bridgeWord(scenario, DIPLOMACY);
    world->military_advisor = w2c_bridgeWord(scenario, ADVISOR);
    b->selection.viewport.x = w2c_bridgeWord(scenario, VIEW_LEFT);
    b->selection.viewport.y = w2c_bridgeWord(scenario, VIEW_TOP);
    b->selection.status = w2c_bridgeWord(status, 0);
    if (leader) {
        w2c_bridgeArmyIn(&b->armies[0], leader);
        b->selection.leader = &b->armies[0];
    }
    return &b->turn;
}

int16_t w2c_chooseMousePointer(const uint8_t *menu, const uint8_t *state, const uint8_t *busy, const uint8_t *screen,
    const uint8_t *mouse, const uint8_t *rects, const uint8_t *scenario, const uint8_t *tiles, const uint8_t *seen,
    const uint8_t *costs, const uint8_t *status, const uint8_t *leader, const uint8_t *keys)
{
    if (w2c_bridgeWord(menu, 0))
        return W2C_CLICK_NONE;
    if (w2c_bridgeWord(state, PANNING))
        return W2C_CLICK_DRAG;
    if (w2c_bridgeWord(state, WAITING))
        return W2C_CLICK_ROUTE;
    if (w2c_bridgeWord(busy, 0) || !w2c_bridgeWord(screen, 0))
        return W2C_CLICK_NONE;
    if (w2c_bridgeWord(scenario, LEVELS + 2 * w2c_bridgeWord(scenario, SIDE)))
        return W2C_CLICK_NONE;
    if (W2C_CALL(w2c_l9aPointInRect)(rects + STRATEGIC, mouse))
        return keys[0] & ALT_HELD ? W2C_CLICK_ROUTE : W2C_CLICK_STRATEGIC;
    if (W2C_CALL(w2c_l9aPointInRect)(rects + TACTICAL, mouse)) {
        W2cPoint tile;
        tile.x = (int16_t)(w2c_bridgeWord(scenario, VIEW_LEFT) + (w2c_bridgeWord(mouse, 0) - MAP_X) / TILE);
        tile.y = (int16_t)(w2c_bridgeWord(scenario, VIEW_TOP) + (w2c_bridgeWord(mouse, 2) - MAP_Y) / TILE);
        return w2c_mapClickModeModifiers(turn_in(scenario, tiles, seen, costs, status, leader), tile, keys[0]);
    }
    return W2C_CALL(w2c_l9aPointInRect)(rects + PANNED, mouse) ? W2C_CLICK_DRAG : W2C_CLICK_NONE;
}
