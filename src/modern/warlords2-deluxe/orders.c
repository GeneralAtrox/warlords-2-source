#include "orders.h"
#include "deluxe.h"
#include <stddef.h>
#include <string.h>

static void emit(W2DArmyOrders *orders, W2DOrderEvent kind, int16_t a, int16_t b, W2DArmy *army)
{
    if (orders->event) {
        orders->event(orders->context, kind, a, b, army);
    } else if (kind == W2D_MOVE_STEP) {
        w2d_relocateSelectedArmies(orders->map, a, b);
    } else if (kind == W2D_MOVE_ARRIVAL) {
        w2d_finishArmyMoveTile(orders->map, a, b);
    }
}

W2DArmy *w2d_collectArmiesAt(W2DArmyOrders *orders, int16_t x, int16_t y, int16_t *count)
{
    W2DArmyMap *map = orders->map;
    W2DArmy *best = NULL;
    int best_priority = 0;
    *count = 0;
    memset(orders->occupants, 0, sizeof(orders->occupants));
    for (int i = map->army_count-1; i >= 0 && *count < 8; --i) {
        W2DArmy *army = &map->armies[i];
        if (army->position.x != x || army->position.y != y) continue;
        orders->occupants[(*count)++] = army;
        int owner = army->owner == 15 ? 8 : army->owner;
        const int8_t *priorities = orders->army_priorities + 29 * owner;
        /* DOS compares the previous best type using the current owner's table. */
        if (!best || best_priority < priorities[best->type]) {
            best = army;
            best_priority = priorities[army->type];
        }
    }
    return best;
}

void w2d_dispatchArmyRouteSteps(W2DArmyOrders *orders, const W2DMove *move, int16_t steps)
{
    W2DArmyMap *map = orders->map;
    W2DPoint at = move->from;
    if ((orders->player_levels[map->finder->world.side] == 1 && orders->announce_computer) || orders->announce_all)
        emit(orders, W2D_ANNOUNCE_GROUP, orders->group_count, 0, map->selected);
    for (int i = 0; i < steps; ++i) {
        w2d_lordsCurmv0(&at.x, &at.y, move->path[i]);
        emit(orders, W2D_MOVE_STEP, at.x, at.y, NULL);
    }
    emit(orders, W2D_MOVE_ARRIVAL, move->status, move->bonus, NULL);
}

void w2d_syncSelectedArmyGroup(W2DArmyOrders *orders)
{
    for (int i = 7; i >= 0; --i) {
        W2DArmy *army = orders->map->group[i];
        if (army && army->owner != -1) emit(orders, W2D_UPDATE_ARMY, 0, 0, army);
    }
}

static void check_ruin_diplomacy(W2DArmyOrders *o, W2DPoint at, unsigned tile,
                                 int owner, int terrain_class, uint8_t *tail)
{
    W2DArmyMap *map = o->map;
    int16_t side = map->finder->world.side;
    if (owner == 0 || owner == side || owner == 15 || o->player_levels[side] != 1 ||
        o->player_modes[side] != 2 || (o->relations[side*8+owner] & 3) ||
        terrain_class != 11 || o->player_levels[owner] != 0) return;
    int16_t index = w2d_getRuinAt(map->ruins, map->ruin_count, at.x, at.y);
    *tail = (uint8_t)index;
    int kind = index >= 0 ? map->ruins[index].kind : o->missing_ruin_kind;
    if (kind == 1 || !(map->tiles[tile+1] & 64)) {
        o->relations[side*8+owner] = (o->relations[side*8+owner] & 0xf0) | 5;
        emit(o, W2D_UPDATE_RELATIONS, side, 0, NULL);
    }
}

static int16_t spend(int16_t points, int cost)
{
    return points < cost ? 0 : (int16_t)(points - cost);
}

int16_t w2d_executeArmyRoute(W2DArmyOrders *o, const W2DMove *move)
{
    W2DArmyMap *map = o->map;
    int group_size = map->group_mode ? o->group_count : 1;
    int16_t points = map->group_mode ? o->group_points : map->selected->movement;
    uint8_t costs[W2D_COST_STEPS], tail = o->cost_tail_scratch;
    int16_t accepted = 0, pending = 0, result = 0;
    W2DPoint at = move->from;
    map->water_change = 0;
    o->affordable = w2d_generateCosting(move, (const uint8_t *)map->finder->frame->terrain, points, costs);
    int16_t steps = o->affordable;
    for (int i = 0; i < steps; ++i) {
        if (move->path[i] == 255 || !w2d_lordsCurmv0(&at.x, &at.y, move->path[i])) {
            result = 4;
            break;
        }
        unsigned tile = 2u * ((unsigned)at.y * W2D_MAP_WIDTH + at.x);
        int owner = map->tiles[tile+1] & 15;
        int kind = map->finder->table.tile_classes[map->tiles[tile]];
        check_ruin_diplomacy(o, at, tile, owner, kind, &tail);
        int side = map->finder->world.side;
        kind = map->finder->table.tile_classes[map->tiles[tile]];
        if (owner != side) {
            if (kind == 10) result = 5;
            else if ((map->tiles[tile+1] & 16) && (o->relations[side*8+owner] & 3)) result = 3;
            if (result) {
                o->encounter = at;
                break;
            }
        }
        int16_t count;
        w2d_collectArmiesAt(o, at.x, at.y, &count);
        if (group_size + count < 9 && (!(map->tiles[tile+1] & 16) || owner == side)) {
            accepted += pending + 1;
            pending = 0;
        } else {
            ++pending;
        }
    }
    if (accepted) {
        int cost = costs[accepted-1];
        w2d_dispatchArmyRouteSteps(o, move, accepted);
        if (map->group_mode) {
            o->group_points = spend(o->group_points, cost);
            for (int i = 7; i >= 0; --i) {
                W2DArmy *army = map->group[i];
                if (army && army->owner != -1) {
                    army->movement = (int8_t)spend(army->movement, cost);
                    emit(o, W2D_UPDATE_ARMY, 0, 0, army);
                }
            }
            tail = 255; /* The descending group loop leaves the adjacent DOS local at -1. */
        } else {
            map->selected->movement = (int8_t)spend(map->selected->movement, cost);
            if (map->selected->position.x != -1) emit(o, W2D_UPDATE_ARMY, 0, 0, map->selected);
        }
    }
    points = map->group_mode ? o->group_points : map->selected->movement;
    if (!w2d_canUseLastArmyMove(map, points) && points < 2) return 2;
    if (accepted && result != 3 && result != 5) {
        /* After 100 accepted steps DOS reads the low byte of the adjacent stack local. */
        int next = accepted == W2D_COST_STEPS ? tail : costs[accepted];
        if (next != 255 && points < next) return 2;
    }
    return result;
}

int16_t w2d_orderSelectedArmy(W2DArmyOrders *o, int16_t x, int16_t y, int16_t quiet)
{
    W2DArmyMap *map = o->map;
    W2DArmy *army = map->selected;
    W2DMove move;
    W2DMoveData data;
    army->order.x = x;
    army->order.y = y;
    w2d_setMoveData(&data, army->position, army->order, o->bonus, o->status, move.path);
    move.from = data.from;
    move.to = data.to;
    move.bonus = data.bonus;
    move.status = data.status;
    if (!w2d_testMovement(map->finder, &move)) {
        if (o->player_levels[map->finder->world.side] == 0) emit(o, W2D_INVALID_ORDER, 0, 0, NULL);
        map->selected->order.x = map->selected->order.y = -1;
        emit(o, W2D_UPDATE_ARMY, 0, 0, map->selected);
        return 1;
    }
    emit(o, W2D_UPDATE_ARMY, 0, 0, map->selected);
    if (quiet) {
        o->affordable = map->route.length = map->route.index = 0;
    } else {
        w2d_buildArmyRoutePreview(&map->route, map->selected->position, move.path);
    }
    int16_t result = w2d_executeArmyRoute(o, &move);
    if (map->water_change) {
        w2d_syncSelectedArmyGroup(o);
        result = 2;
    }
    if (!quiet) {
        emit(o, W2D_UPDATE_ORDER_VIEW, 1, 0, NULL);
        emit(o, W2D_UPDATE_ORDER_PANEL, 0, 0, NULL);
        emit(o, W2D_FINISH_ORDER_VIEW, 0, 0, NULL);
    }
    return result;
}
