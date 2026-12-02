#include "movement.h"
#include "search.h"

#include <stddef.h>
#include <string.h>

enum { GROUP_NORMAL = 1, GROUP_FLY = 2, SEA = 8, LAND = 16 };

uint8_t w2c_terrainCost(const W2cMove *move, uint8_t terrain, int sea_bonus,
                        int16_t *stop_at_port)
{
    if (*stop_at_port)
        return 128;
    uint8_t cost = terrain & 7;
    if (move->status == GROUP_FLY) {
        if ((terrain & SEA) && !(terrain & LAND))
            return 2;
        return cost == 1 ? 1 : 2;
    }
    if (move->status == GROUP_NORMAL) {
        if (!(terrain & LAND) && (!!(terrain & SEA) != !!sea_bonus))
            *stop_at_port = 1;
        if (cost > 2 && (((move->bonus & 1) && (terrain & 32)) ||
                         ((move->bonus & 2) && (terrain & 64))))
            return 2;
    }
    return cost;
}

int16_t w2c_generateCosting(const W2cMove *move, const uint8_t *terrain,
                            int16_t movement_points, uint8_t *costs)
{
    W2cPoint position = move->from;
    int16_t total = 0, legal = 0, stop = 0;
    if (costs)
        memset(costs, W2C_END_OF_PATH, W2C_MAX_COST);
    for (int i = 0; i < W2C_MAX_COST; ++i) {
        if (move->path[i] == W2C_END_OF_PATH || !w2c_lordsCurmv0(&position, move->path[i]))
            break;
        size_t tile = (size_t)position.x * W2C_MAP_HEIGHT + position.y;
        total += w2c_terrainCost(move, terrain[tile], move->bonus & SEA, &stop);
        if (costs)
            costs[i] = total < 255 ? (uint8_t)total : 255;
        if (total <= movement_points)
            ++legal;
        else if (!costs)
            break;  /* Each remaining cost is nonnegative; only the count was requested. */
    }
    return legal;
}

int16_t w2c_lordsDirection(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    if (x1 == x2)
        return y1 == y2 ? W2C_END_OF_PATH : (y2 < y1 ? 0 : 4);
    if (x2 < x1)
        return y1 == y2 ? 6 : (y2 < y1 ? 7 : 5);
    return y1 == y2 ? 2 : (y2 < y1 ? 1 : 3);
}

int16_t w2c_setShortDist(W2cMove *move, const W2cTerrainMap *map)
{
    size_t from = (size_t)move->from.y * W2C_MAP_WIDTH + move->from.x;
    size_t to = (size_t)move->to.y * W2C_MAP_WIDTH + move->to.x;
    uint8_t old_terrain = map->classes[(uint8_t)map->tiles[from]];
    uint8_t new_terrain = map->classes[(uint8_t)map->tiles[to]];
    if (move->status != GROUP_FLY) {
        int old_water = old_terrain == 2 || old_terrain == 3;
        int new_water = new_terrain == 2 || new_terrain == 3;
        if (old_water != new_water || !map->move_cost[new_terrain])
            return 0;
    }
    move->path[0] = (uint8_t)w2c_lordsDirection(move->from.x, move->from.y, move->to.x, move->to.y);
    return 1;
}

void w2c_setMoveMemory(W2cMovement *system)
{
    if (system->allocate) {
        system->allocate(system, 34944u);
        system->allocate(system, 17472u);
        system->allocate(system, 4280u);
    }
    system->memory_ready = 1;
    w2c_clearStorePaths(system->cache, 1);
}

int16_t w2c_testMovement(W2cMovement *system, W2cMove *move)
{
    W2cMapDistance metric = system->distance ? system->distance : w2c_lordsDistance;
    int16_t distance = metric(move->to.x, move->to.y, move->from.x, move->from.y);
    if (move->to.x < 0 || move->to.x >= W2C_MAP_WIDTH ||
        move->to.y < 0 || move->to.y >= W2C_MAP_HEIGHT)
        return 0;
    if (!system->memory_ready)
        w2c_setMoveMemory(system);
    memset(move->path, W2C_END_OF_PATH, sizeof(move->path));
    if (!(move->bonus & 16)) {
        if (w2c_checkStore(system->cache, move, 0) ||
            (distance >= 15 && w2c_checkStore(system->cache, move, 1)) ||
            (distance == 1 && w2c_setShortDist(move, &system->map)))
            return 1;
    }
    if (system->prepare)
        system->prepare(system, move, distance);
    else
        w2c_setLegal(system, move, distance);
    size_t tile = (size_t)move->to.x * W2C_MAP_HEIGHT + move->to.y;
    int16_t result = 0;
    if (system->weights[tile] != 30001 || (system->terrain[tile] & 128)) {
        system->weights[tile] = -1;
        for (int16_t pass = 0; pass < 2 && !result; ++pass)
            result = system->scan ? system->scan(system, move, pass) : w2c_doScan(system, move, pass);
        if (result == 1 && !(move->bonus & 16)) {
            if (system->trace)
                system->trace(system, move);
            else
                w2c_generatePath(system, move);
            if (system->debug_key == 13)
                system->debug_trace(system, move);
            w2c_setStorePath(system->cache, distance, move, distance >= 15, metric);
        }
    }
    if (system->reset)
        system->reset(system, move);
    else if (system->search)
        w2c_resetLegal(system, move, 0);
    return result;
}

void w2c_scanThisArmyLoc(W2cMovement *system, int16_t distance, W2cPoint position,
                         int16_t status, int16_t bonus)
{
    W2cMove move;
    system->ai_scan_distance = distance;
    move.from = move.to = position;
    move.status = status;
    move.bonus = bonus | 16;
    w2c_testMovement(system, &move);
}
