#include "dlane18_e.h"

#include <string.h>

#include "pilot_da.h"
#include "saved_player.h"

/* 2.2.4 9789:061f (W3 0.10b War3/select.cpp:665 setUpGroup): the live w2d_prepareGroupMovement (saved_player.c)
   over the original's blocks. The live function sums up a compact group already in place; the original first
   compacts its eight cells, keeps the group's hero (ds:0x8048), and afterwards defaults the selected army, gives
   the group the order x, y and, on a human side's turn, shows the selected army's route. Those steps are done here
   around the live call; the route's callees are the original routines. */

enum { BONUS = 0, STATUS = 2, COUNT = 4, POINTS = 6 };
enum { ROUTE_LENGTH = 0, ROUTE_INDEX = 2, ROUTE_AFFORDABLE = 4 };
enum { GROUP_SIZE = 8, HERO_TYPE = 28, EMBARKED = 0x1000 };
enum { GAME_SIDE = 0x110, GAME_COMPUTER = 0xd0 };

/* The original's 8f1a:0999 asks the item query about each hero on foot; the live count scans the items itself,
   so the query's scratch (left by the last hero asked) is written here. */
static void query_heroes(const W2DSavedCitySession *s, int n, const uint8_t *cells, uint8_t *game, uint8_t *count,
                         uint8_t *list, uint8_t *names)
{
    for (int i = 0; i < n; ++i) {
        const W2DArmy *army = s->map.group[i];
        if (army->type != HERO_TYPE || (army->flags & EMBARKED))
            continue;
        const uint32_t far = l18e_far(cells + 4 * i);
        const int16_t index = w2d_armyIndexFromFar(game, (uint16_t)far, (uint16_t)(far >> 16), L18E_ARMY_SEGMENT);
        w2d_itemQueryScratch(game, index, count, list, names);
    }
}

void w2d_prepareGroupMovementBlocks(int16_t x, int16_t y, uint8_t *cells, uint8_t *armies, uint8_t *vars,
                                    uint8_t *mode, const uint8_t *attributes, uint8_t *game, uint8_t *route,
                                    uint8_t *count, uint8_t *list, uint8_t *names, const uint8_t *move,
                                    const uint8_t *path, const uint8_t *costs)
{
    static W2DSavedPlayer player;
    static W2DSavedCitySession session;
    uint8_t group[4 * GROUP_SIZE];
    int n = 0;

    memcpy(group, cells, sizeof group);
    memset(cells, 0, sizeof group);
    for (int i = 0; i < GROUP_SIZE; ++i)
        if (l18e_far(group + 4 * i))
            memcpy(cells + 4 * n++, group + 4 * i, 4);
    const W2DArmy *selected = l18e_army(armies, l18e_far(cells + L18E_SELECTED));
    if (selected) {
        if (selected->type == HERO_TYPE)
            memcpy(cells + L18E_HERO, cells + L18E_SELECTED, 4);
        else
            memset(cells + L18E_HERO, 0, 4);
    }

    memset(&player, 0, sizeof player);
    memset(&session, 0, sizeof session);
    player.state = game;
    memcpy(player.attributes, attributes, sizeof player.attributes);
    session.player = &player;
    session.map.armies = (W2DArmy *)armies;
    for (int i = 0; i < n; ++i)
        session.map.group[i] = l18e_army(armies, l18e_far(cells + 4 * i));
    w2d_prepareGroupMovement(&session, n);
    query_heroes(&session, n, cells, game, count, list, names);

    for (int i = 0; i < n && !l18e_far(cells + L18E_HERO); ++i)
        if (session.map.group[i]->type == HERO_TYPE)
            memcpy(cells + L18E_HERO, cells + 4 * i, 4);
    const W2DArmyOrders *orders = &player.orders;
    l18e_wr16(vars, BONUS, orders->bonus);
    l18e_wr16(vars, STATUS, orders->status);
    l18e_wr16(vars, COUNT, orders->group_count);
    l18e_wr16(vars, POINTS, orders->group_points);
    *mode = (uint8_t)session.map.group_mode;

    if (!l18e_far(cells + L18E_SELECTED))
        memcpy(cells + L18E_SELECTED, cells, 4);
    selected = l18e_army(armies, l18e_far(cells + L18E_SELECTED));
    for (int i = GROUP_SIZE - 1; i >= 0; --i) {
        W2DArmy *army = l18e_army(armies, l18e_far(cells + 4 * i));
        if (selected && army) {
            army->order.x = x;
            army->order.y = y;
        }
    }
    const int16_t side = l18e_rd16(game, GAME_SIDE);
    if (!l18e_rd16(game, GAME_COMPUTER + 2 * side) && selected->order.x >= 0 && selected->order.y >= 0) {
        W2D_CALL(w2d_l18e_setMoveData)(move, path);
        W2D_CALL(w2d_l18e_testMovement)(move);
        const int16_t affordable = W2D_CALL(w2d_l18e_costing)(move, orders->group_points, costs);
        l18e_wr16(route, ROUTE_AFFORDABLE, affordable);
        W2D_CALL(w2d_l18e_routePreview)(selected->position.x, selected->position.y, path);
    } else {
        memset(route, 0, 6);
    }
}
