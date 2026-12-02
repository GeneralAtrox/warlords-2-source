#include "movement.h"
#include "deluxe.h"
#include <string.h>

int16_t w2d_setShortDist(W2DMove *move, int16_t from_class, int16_t to_class, int16_t to_cost)
{
    int from_sea = from_class == 2 || from_class == 3;
    int to_sea = to_class == 2 || to_class == 3;
    if (to_cost == 7 || (move->status != 2 && (from_sea != to_sea || to_cost == 0)))
        return 0;
    move->path[0] = (uint8_t)w2d_lordsDirection(move->from.x, move->from.y, move->to.x, move->to.y);
    return 1;
}

int16_t w2d_terrainInfo(uint8_t tile, int16_t *sea, int16_t *land)
{
    *sea = tile & 8;
    *land = tile & 16;
    return tile & 7;
}

int16_t w2d_terrainCost(const W2DMove *move, uint8_t tile, int16_t bonus, int16_t *stop_at_port)
{
    int16_t cost = tile & 7;
    int sea = tile & 8, land = tile & 16;
    if (*stop_at_port)
        return 128;
    if (move->status == 2)
        return (sea && !land) || cost != 1 ? 2 : 1;
    if (move->status == 1) {
        if (((bonus & 32) && !land && sea) || ((bonus & 8) && !sea && land))
            *stop_at_port = 1;
        if (cost > 2 && (((move->bonus & 1) && (tile & 32)) || ((move->bonus & 2) && (tile & 64))))
            cost = 2;
    }
    return cost;
}

int16_t w2d_generateCosting(const W2DMove *move, const uint8_t *terrain,
                            int16_t movement_points, uint8_t *costs)
{
    W2DPoint point = move->from;
    int16_t moves = 0, total = 0, stop_at_port = 0;
    if (costs) memset(costs, W2D_PATH_END, W2D_COST_STEPS);
    for (int i = 0; i < W2D_COST_STEPS; ++i) {
        if (move->path[i] == W2D_PATH_END || !w2d_lordsCurmv0(&point.x, &point.y, move->path[i]))
            break;
        total += w2d_terrainCost(move, terrain[point.x * W2D_MAP_HEIGHT + point.y],
                                move->bonus, &stop_at_port);
        if (costs) costs[i] = total < 255 ? (uint8_t)total : 255;
        if (total <= movement_points) ++moves;
    }
    return moves;
}

void w2d_clearStore(W2DRouteCache *cache, unsigned slot)
{
    memset(&cache->slots[slot], 0, sizeof(cache->slots[slot]));
}

void w2d_clearStorePaths(W2DRouteCache *cache, int ready)
{
    if (ready) {
        for (unsigned i = W2D_CACHE_SLOTS; i > 0; --i)
            w2d_clearStore(cache, i - 1);
    }
}

int16_t w2d_onStorePath(const W2DRouteCache *cache, W2DPoint from, unsigned slot)
{
    const W2DRoute *route = &cache->slots[slot];
    W2DPoint point = route->from;
    for (int16_t i = 0; i < W2D_PATH_LENGTH; ++i) {
        if (route->path[i] == W2D_PATH_END) return -1;
        if (from.x == point.x && from.y == point.y) return i;
        if (!w2d_lordsCurmv0(&point.x, &point.y, route->path[i])) return -1;
    }
    return -1;
}

int16_t w2d_checkThisStore(W2DRouteCache *cache, W2DMove *move, unsigned slot)
{
    W2DRoute *route = &cache->slots[slot];
    if (move->to.x != route->to.x || move->to.y != route->to.y ||
        move->status != route->status || move->bonus != route->bonus) return 0;
    int16_t start = w2d_onStorePath(cache, move->from, slot);
    if (start < 0) return 0;
    memcpy(move->path, route->path + start, W2D_PATH_LENGTH - (unsigned)start);
    route->count = 2;
    return 1;
}

int16_t w2d_checkStore(W2DRouteCache *cache, W2DMove *move, int full)
{
    if (!full) return w2d_checkThisStore(cache, move, 0);
    for (unsigned i = 1; i < W2D_CACHE_SLOTS; ++i)
        if (w2d_checkThisStore(cache, move, i)) return 1;
    return 0;
}

void w2d_setStorePath(W2DRouteCache *cache, int16_t distance, const W2DMove *move, int full)
{
    int slot = 0;
    if (full) {
        int16_t shortest = 10000;
        int shortest_slot = -1;
        for (slot = 1; slot < W2D_CACHE_SLOTS; ++slot) {
            const W2DRoute *route = &cache->slots[slot];
            if (!route->count) break;
            int16_t size = w2d_lordsDistance(route->to.x, route->to.y, route->from.x, route->from.y);
            if (size < shortest) {
                shortest = size;
                shortest_slot = slot;
            }
        }
        if (slot == W2D_CACHE_SLOTS) {
            if (shortest_slot < 0 || shortest >= distance) return;
            slot = shortest_slot;
        }
    }
    W2DRoute *route = &cache->slots[slot];
    memcpy(route->path, move->path, W2D_PATH_LENGTH);
    route->count = 2;
    route->status = move->status;
    route->bonus = move->bonus;
    route->from = move->from;
    route->to = move->to;
}

void w2d_andTrackIt(const W2DMove *move, void *context, void (*centre)(void *, int16_t, int16_t))
{
    W2DPoint point = move->from;
    for (unsigned i = 0; ; ++i) {
        centre(context, point.x, point.y);
        if (i == W2D_PATH_LENGTH || move->path[i] == W2D_PATH_END ||
            !w2d_lordsCurmv0(&point.x, &point.y, move->path[i])) return;
    }
}

static int16_t tile_class(const W2DTerrainTable *table, int16_t x, int16_t y)
{
    uint16_t index = (uint16_t)(2 * ((int32_t)y * W2D_MAP_WIDTH + x));
    return table->tile_classes[table->tile_bytes[index]];
}

int16_t w2d_inPortCity(const W2DTerrainTable *table, int16_t x, int16_t y)
{
    static const uint8_t perimeter[] = {0, 2, 2, 4, 4, 4, 6, 6, 6, 0, 0, 0};
    if (tile_class(table, x - 1, y) == 10) --x;
    if (tile_class(table, x, y - 1) == 10) --y;
    for (unsigned i = 0; i < sizeof(perimeter); ++i) {
        if (!w2d_lordsCurmv0(&x, &y, perimeter[i])) return 0;
        int16_t terrain = tile_class(table, x, y);
        if (terrain >= 1 && terrain <= 3) return 1;
    }
    return 0;
}

void w2d_setMoveMemory(W2DPathfinder *state)
{
    state->frame = state->allocate_frame(state->context);
    state->ready = 1;
    w2d_clearStorePaths(&state->frame->cache, state->ready);
}

W2DMovementFrame *w2d_lockMapSystem(W2DPathfinder *state)
{
    if (!state->ready) w2d_setMoveMemory(state);
    return state->frame;
}

void w2d_unlockMapSystem(void)
{
}

int16_t w2d_testMovement(W2DPathfinder *state, W2DMove *move)
{
    int16_t distance = w2d_lordsDistance(move->to.x, move->to.y, move->from.x, move->from.y);
    if (move->to.x < 0 || move->to.y < 0 || move->to.x >= W2D_MAP_WIDTH || move->to.y >= W2D_MAP_HEIGHT)
        return 0;
    if (!state->ready) w2d_setMoveMemory(state);
    memset(move->path, W2D_PATH_END, sizeof(move->path));
    if (!(move->bonus & 16)) {
        if (w2d_checkStore(&state->frame->cache, move, 0)) return 1;
        if (distance >= 15 && w2d_checkStore(&state->frame->cache, move, 1)) return 1;
        if (distance == 1) {
            int16_t from = tile_class(&state->table, move->from.x, move->from.y);
            int16_t to = tile_class(&state->table, move->to.x, move->to.y);
            if (w2d_setShortDist(move, from, to, state->table.class_costs[to])) return 1;
        }
    }
    if (state->set_legal) state->set_legal(state->context, move, distance);
    else w2d_setLegal(state, move, distance);
    int16_t result = 0;
    W2DMovementFrame *frame = state->frame;
    if (frame->weights[move->to.x][move->to.y] != 30001 || (frame->terrain[move->to.x][move->to.y] & 128)) {
        frame->weights[move->from.x][move->from.y] = -10;
        for (int16_t pass = 0; pass < 2 && !result; ++pass)
            result = state->scan ? state->scan(state->context, move, pass) : w2d_doScan(state, move, pass);
        if (result == 1 && !(move->bonus & 16)) {
            if (state->generate_path) state->generate_path(state->context, move);
            else w2d_generatePath(state, move);
            w2d_setStorePath(&state->frame->cache, distance, move, distance >= 15);
        }
    }
    if (state->reset_legal) state->reset_legal(state->context, move, 0);
    else w2d_resetLegal(state, move, 0);
    return result;
}

void w2d_scanThisArmyLoc(W2DPathfinder *state, int16_t radius, int16_t x, int16_t y,
                         int16_t status, int16_t bonus)
{
    W2DMove move;
    state->scan_radius = radius;
    move.from.x = move.to.x = x;
    move.from.y = move.to.y = y;
    move.bonus = bonus | 16;
    move.status = status;
    w2d_testMovement(state, &move);
}
