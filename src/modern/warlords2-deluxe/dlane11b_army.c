#include "dlane11b.h"
#include <string.h>

/* Deluxe 2.2.4 6e89:0724 and 6e89:0679: moving the selected army along its route. The original's screen, wait and
 * network routines are reached through the live map's visit_view and the orders' event callback; here both forward
 * to the original routines (traced). */

enum { L11B_TILES_ARMIES = 0x8880, L11B_ARMIES = 40 };

static int16_t l11b_visit(void *context, W2DArmyMapEvent kind, int16_t a, int16_t b, int16_t c)
{
    (void)context;
    switch (kind) {
    case W2D_BEGIN_MAP_UPDATE:
        W2D_CALL(w2d_l11_bSetFutureWait)(c);
        break;
    case W2D_COMPUTER_MOVE:
        W2D_CALL(w2d_l11_bComputerMove)(a, b);
        break;
    case W2D_QUERY_MAP_SQUARE:
        return W2D_CALL(w2d_l11_bSquareShown)(a, b);
    case W2D_DRAW_MAP_SQUARE:
        W2D_CALL(w2d_l11_bDrawSquare)(a, b, c);
        break;
    case W2D_QUERY_SECOND_VIEW:
        return W2D_CALL(w2d_l11_bCanSelect)(a, b);
    case W2D_DRAW_SECOND_VIEW:
        W2D_CALL(w2d_l11_bSelectAt)(a, b, c);
        break;
    case W2D_END_MAP_UPDATE:
        W2D_CALL(w2d_l11_bFutureWait)();
        break;
    }
    return 0;
}

/* 6e89:0724 (x, y). selected is the army behind ds:0x804c (NULL when that pointer is 0), g0..g7 the group behind
 * the far pointers at ds:0x8028 (NULL for a 0 entry), update the byte ds:0x783a, mode the group-mode byte ds:0xebe,
 * index the route index word ds:0x3337. tiles is the map segment 3dc1 with its army bank at +0x8880 and state the
 * game-state segment (army count 0x181). Whether the side to move is computer-run comes from 654d:0a84. */
void w2d_relocateSelectedArmiesBlocks(int16_t x, int16_t y, uint8_t *selected, uint8_t *g0, uint8_t *g1, uint8_t *g2,
                                      uint8_t *g3, uint8_t *g4, uint8_t *g5, uint8_t *g6, uint8_t *g7,
                                      const uint8_t *update, const uint8_t *mode, uint8_t *index, uint8_t *tiles,
                                      const uint8_t *state)
{
    static W2DArmyMap map;
    static W2DPathfinder finder;
    uint8_t *const group[8] = {g0, g1, g2, g3, g4, g5, g6, g7};
    int16_t count = (int16_t)l11b_rd16(state + 0x181);
    memset(&map, 0, sizeof(map));
    memset(&finder, 0, sizeof(finder));
    finder.world.computer_controlled = W2D_CALL(w2d_l11_bComputerTurn)();
    map.finder = &finder;
    map.tiles = tiles;
    map.armies = (W2DArmy *)(tiles + L11B_TILES_ARMIES);
    map.army_count = count < 0 || count > L11B_ARMIES ? 0 : count;
    map.selected = (W2DArmy *)selected;
    for (int i = 0; i < 8; ++i)
        map.group[i] = (W2DArmy *)group[i];
    map.group_mode = mode[0];
    map.map_update = update[0];
    map.route.index = (int16_t)l11b_rd16(index);
    map.visit_view = l11b_visit;
    w2d_relocateSelectedArmies(&map, x, y);
    l11b_wr16(index, (uint16_t)map.route.index);
}

/* The orders' events (also used by dlane11b_route.c): 1762:1314 gets the group size, the announced army's far address and the group table. */
void w2d_l11b_orderEvent(void *context, W2DOrderEvent kind, int16_t a, int16_t b, W2DArmy *army)
{
    (void)context;
    if (kind == W2D_ANNOUNCE_GROUP)
        W2D_CALL(w2d_l11_bApplyGroups)(a, (const uint8_t *)army, NULL);
    else if (kind == W2D_MOVE_STEP)
        W2D_CALL(w2d_l11_bSendGroupPosition)(a, b);
    else if (kind == W2D_MOVE_ARRIVAL)
        W2D_CALL(w2d_l11_bSendStepResult)(a, b);
    else if (kind == W2D_UPDATE_ARMY)
        W2D_CALL(w2d_l11_bUpdateArmy)((const uint8_t *)army);
    else if (kind == W2D_UPDATE_RELATIONS)
        W2D_CALL(w2d_l11_bDiplomacyRow)(a);
    else if (kind == W2D_INVALID_ORDER)
        W2D_CALL(w2d_l11_bInvalidOrder)();
    else if (kind == W2D_UPDATE_ORDER_VIEW)
        W2D_CALL(w2d_l11_bOrderView)(a);
    else if (kind == W2D_UPDATE_ORDER_PANEL)
        W2D_CALL(w2d_l11_bOrderPanel)();
    else if (kind == W2D_FINISH_ORDER_VIEW)
        W2D_CALL(w2d_l11_bFinishOrderView)();
}

/* 6e89:0679 (move, steps). move is the original's move record (from +0, to +4, bonus +8, status +0xa) and path the
 * directions behind its far pointer at +0xc. flags is ds:0x783d (announce every group) and ds:0x783e (announce for
 * a computer-run side), count the group size word ds:0x7fe8 and selected the army behind ds:0x804c, which the
 * original only passes on to 1762:1314. */
void w2d_dispatchArmyRouteStepsBlocks(const uint8_t *move, const uint8_t *path, int16_t steps, const uint8_t *flags,
                                      const uint8_t *count, const uint8_t *selected, const uint8_t *state)
{
    static W2DArmyOrders orders;
    static W2DArmyMap map;
    static W2DPathfinder finder;
    static W2DMove route;
    int16_t levels[8];
    for (int i = 0; i < 8; ++i)
        levels[i] = (int16_t)l11b_rd16(state + 0xd0 + 2 * i);
    memset(&orders, 0, sizeof(orders));
    memset(&map, 0, sizeof(map));
    memset(&finder, 0, sizeof(finder));
    memset(&route, 0, sizeof(route));
    memcpy(&route, move, 12);
    memcpy(route.path, path, sizeof(route.path));
    finder.world.side = (int16_t)l11b_rd16(state + 0x110);
    map.finder = &finder;
    map.selected = (W2DArmy *)selected;
    orders.map = &map;
    orders.player_levels = levels;
    orders.group_count = (int16_t)l11b_rd16(count);
    orders.announce_all = flags[0];
    orders.announce_computer = flags[1];
    orders.event = w2d_l11b_orderEvent;
    w2d_dispatchArmyRouteSteps(&orders, &route, steps);
}
