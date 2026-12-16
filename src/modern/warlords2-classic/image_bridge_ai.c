#include "image_bridge.h"
#include <string.h>

#include "pilot_a.h"

typedef char cache_is_4280[sizeof(W2cPathCache) == 4280 ? 1 : -1];
typedef char weights_are_34944[sizeof(((W2cBridge *)0)->weights) == 34944 ? 1 : -1];

static int16_t move_cost[12], random_cost[12];

static void words12(int16_t *out, const uint8_t *in, int count)
{
    for (int i = 0; i < 12; ++i) out[i] = i < count ? w2c_bridgeWord(in, 2u * (unsigned)i) : 0;
}

void w2c_bridgeMovementIn(W2cBridge *b, const W2cMovementImage *g)
{
    W2cMovement *m = &b->movement;
    W2cSearch *r = &b->rules;
    if (g->weights) memcpy(b->weights, g->weights, sizeof(b->weights));
    if (g->terrain) memcpy(b->terrain, g->terrain, sizeof(b->terrain));
    if (g->cache) memcpy(&b->cache, g->cache, sizeof(b->cache));
    if (g->ready) m->memory_ready = w2c_bridgeWord(g->ready, 0);
    if (g->radius) r->radius = w2c_bridgeWord(g->radius, 0);
    if (g->sea_penalty) r->sea_penalty = w2c_bridgeWord(g->sea_penalty, 0);
    if (g->ai_distance) m->ai_scan_distance = w2c_bridgeWord(g->ai_distance, 0);
    if (g->random_map) r->random_map = w2c_bridgeWord(g->random_map, 0);
    if (g->last_player) r->terrain_side = w2c_bridgeWord(g->last_player, 0);
    if (g->flag1de) r->cities_marked = w2c_bridgeWord(g->flag1de, 0);
    if (g->marked) r->marked_city = w2c_bridgeWord(g->marked, 0);
    words12(move_cost, g->move_costs, g->move_costs ? g->move_cost_words : 0);
    if (g->fill) move_cost[10] = g->fill[0];
    m->map.move_cost = move_cost;
    if (g->random_costs) {
        words12(random_cost, g->random_costs, 12);
        r->random_move_cost = random_cost;
    }
    if (g->hidden_map) r->hidden_map = w2c_bridgeWord(g->hidden_map, 0);
    if (g->seen) r->visibility = g->seen;
    if (g->side) r->current_side = w2c_bridgeWord(g->side, 0);
    if (g->side && g->side_types && g->human_override)
        r->computer_turn = w2c_isComputerTurn(g->side, g->side_types, g->human_override);
    if (g->tiles) w2c_bridgeTilesIn(b, g->tiles, W2C_GAME_CELLS);
    if (g->classes) w2c_bridgeClassesIn(b, g->classes);
    if (g->city_count) {
        int16_t count = w2c_bridgeWord(g->city_count, 0);
        int n = g->city_records > count ? g->city_records : count;
        if (n < 0) n = 0;
        if (n > W2C_GAME_CITIES) n = W2C_GAME_CITIES;
        r->city_count = count;
        for (int i = 0; g->cities && i < n; ++i) {
            const uint8_t *row = g->cities + (size_t)i * W2C_BRIDGE_CITY;
            b->cities[i].position = w2c_bridgePoint(row, 0);
            b->cities[i].owner = row[21];
        }
    }
}

void w2c_bridgeMovementOut(const W2cBridge *b, const W2cMovementImage *g)
{
    const W2cMovement *m = &b->movement;
    const W2cSearch *r = &b->rules;
    if (g->weights) memcpy(g->weights, b->weights, sizeof(b->weights));
    if (g->terrain) memcpy(g->terrain, b->terrain, sizeof(b->terrain));
    if (g->cache) memcpy(g->cache, &b->cache, sizeof(b->cache));
    if (g->ready) w2c_bridgePut(g->ready, 0, m->memory_ready);
    if (g->radius) w2c_bridgePut(g->radius, 0, r->radius);
    if (g->sea_penalty) w2c_bridgePut(g->sea_penalty, 0, r->sea_penalty);
    if (g->ai_distance) w2c_bridgePut(g->ai_distance, 0, m->ai_scan_distance);
    if (g->random_map) w2c_bridgePut(g->random_map, 0, r->random_map);
    if (g->last_player) w2c_bridgePut(g->last_player, 0, r->terrain_side);
    if (g->flag1de) w2c_bridgePut(g->flag1de, 0, r->cities_marked);
    if (g->marked) w2c_bridgePut(g->marked, 0, r->marked_city);
}

void w2c_bridgeMovementMoveIn(W2cMove *move, const uint8_t *record, const uint8_t *path, unsigned path_bytes)
{
    memset(move, 0, sizeof(*move));
    move->from = w2c_bridgePoint(record, 0);
    move->to = w2c_bridgePoint(record, 4);
    move->bonus = w2c_bridgeWord(record, 8);
    move->status = w2c_bridgeWord(record, 10);
    if (path) memcpy(move->path, path, path_bytes);
}

void w2c_bridgeMovementMoveOut(const W2cMove *move, uint8_t *record, uint8_t *path, unsigned path_bytes)
{
    if (record) {
        w2c_bridgePutPoint(record, 0, move->from);
        w2c_bridgePutPoint(record, 4, move->to);
        w2c_bridgePut(record, 8, move->bonus);
        w2c_bridgePut(record, 10, move->status);
    }
    if (path) memcpy(path, move->path, path_bytes);
}

static W2cMovementImage *host_image;
static uint8_t **host_handle[3], **host_lock[3];
static unsigned host_requests;

void w2c_bridgeMovementLock(uint8_t **handle[3], uint8_t **lock[3], unsigned first, unsigned last)
{
    for (unsigned i = first; i <= last; ++i) *lock[i] = *handle[i];
}

static void host_allocate(W2cMovement *m, uint16_t bytes)
{
    unsigned n = host_requests++;
    if (n >= 3) return;
    uint8_t *block = w2c_blockAlloc(bytes);
    *host_handle[n] = block;
    if (n == 0) {
        host_image->weights = block;
        memset(m->weights, 0, bytes);
    } else if (n == 1) {
        host_image->terrain = block;
        memset(m->terrain, 0, bytes);
    } else {
        host_image->cache = block;
        *host_lock[2] = block;
    }
}

static void host_prepare(W2cMovement *m, W2cMove *move, int16_t distance)
{
    w2c_bridgeMovementLock(host_handle, host_lock, 0, 1);
    w2c_setLegal(m, move, distance);
}

void w2c_bridgeMovementHost(W2cBridge *b, W2cMovementImage *image, uint8_t **handle[3], uint8_t **lock[3])
{
    host_image = image;
    host_requests = 0;
    for (int i = 0; i < 3; ++i) {
        host_handle[i] = handle[i];
        host_lock[i] = lock[i];
    }
    b->movement.allocate = host_allocate;
    b->movement.prepare = host_prepare;
}

static W2cAiImage ai_image;

W2cAiImage *w2c_bridgeAiSelf(void)
{
    return &ai_image;
}

W2cAiImage *w2c_bridgeAiReset(void)
{
    memset(&ai_image, 0, sizeof(ai_image));
    ai_image.b = w2c_bridgeReset();
    ai_image.b->turn.world_map = &ai_image.nw;
    ai_image.b->turn.computer = &ai_image.ai;
    ai_image.ai.random = &ai_image.random;
    ai_image.ai.unit_grades = ai_image.grades;
    ai_image.ai.unit_records = ai_image.b->traits;
    ai_image.ai.city_defence = ai_image.b->defence;
    return &ai_image;
}

void w2c_bridgeAiPlayerIn(W2cAiImage *g, int side, const uint8_t *r)
{
    W2cAIPlayer *p = &g->ai.player[side];
    w2c_bridgeWordsIn(p->settings, r, 43);
    memcpy(p->role, r + 0x56, 100);
    memcpy(p->turns_held, r + 0xba, 100);
    memcpy(p->flags, r + 0x11e, 100);
    memcpy(p->garrison, r + 0x182, 100);
    memcpy(p->reserve, r + 0x1e6, 100);
    p->plan_count = w2c_bridgeWord(r, 0x24a);
    w2c_bridgeWordsIn((int16_t *)p->plans, r + 0x24c, 4 * 46);
    w2c_bridgeWordsIn(&p->opponent[0][0], r + 0x3bc, 56);
}

void w2c_bridgeAiPlayerOut(const W2cAiImage *g, int side, uint8_t *r)
{
    const W2cAIPlayer *p = &g->ai.player[side];
    w2c_bridgeWordsOut(r, p->settings, 43);
    memcpy(r + 0x56, p->role, 100);
    memcpy(r + 0xba, p->turns_held, 100);
    memcpy(r + 0x11e, p->flags, 100);
    memcpy(r + 0x182, p->garrison, 100);
    memcpy(r + 0x1e6, p->reserve, 100);
    w2c_bridgePut(r, 0x24a, p->plan_count);
    w2c_bridgeWordsOut(r + 0x24c, (const int16_t *)p->plans, 4 * 46);
    w2c_bridgeWordsOut(r + 0x3bc, &p->opponent[0][0], 56);
}

void w2c_bridgeAiCitiesRaw(W2cAiImage *g, const uint8_t *records, int count)
{
    g->records = count < 0 ? 0 : count > W2C_GAME_CITIES ? W2C_GAME_CITIES : count;
    w2c_bridgeCitiesRawIn(g->b, (int16_t)g->records, records);
    memcpy(g->nw.region, g->b->region, sizeof(g->nw.region));
}

void w2c_bridgeAiCitiesIn(W2cAiImage *g, const uint8_t *table, int records)
{
    /* The original can address a record past the logical count. */
    int count = w2c_bridgeWord(table, 0);
    w2c_bridgeAiCitiesRaw(g, table + 2, records);
    g->b->rules.city_count = (int16_t)(count < 0 ? 0 : count > g->records ? g->records : count);
}

void w2c_bridgeAiCitiesRawOut(W2cAiImage *g, uint8_t *records)
{
    memcpy(g->b->region, g->nw.region, sizeof(g->nw.region));
    w2c_bridgeCitiesRawOut(g->b, (int16_t)g->records, records);
}

void w2c_bridgeAiCitiesOut(W2cAiImage *g, uint8_t *table)
{
    w2c_bridgeAiCitiesRawOut(g, table + 2);
}

void w2c_bridgeAiActiveIn(W2cAiImage *g, const uint8_t *words16)
{
    w2c_bridgeWordsIn(g->b->turn.active, words16, 8);
    w2c_bridgeWordsIn(g->b->turn.order, words16 + 16, 8);
}

void w2c_bridgeLinksIn(W2cNewWorld *world, const uint8_t *links, int n)
{
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < 6; ++j) {
            world->neighbour[i][j] = links[i * 6 + j];
            world->cost[i][j] = links[0x258 + i * 6 + j];
        }
}

void w2c_bridgeAiCityTiles(W2cAiImage *g, const uint8_t *map)
{
    for (int i = 0; i < g->records; ++i) {
        W2cPoint p = g->b->cities[i].position;
        if (p.x < 0 || p.x >= W2C_MAP_WIDTH || p.y < 0 || p.y >= W2C_MAP_HEIGHT)
            continue;
        g->b->tiles[p.y * W2C_MAP_WIDTH + p.x] = (uint16_t)w2c_bridgeWord(map, 2u * (unsigned)(p.y * W2C_MAP_WIDTH + p.x));
    }
}

void w2c_bridgeAiGoldIn(W2cAiImage *g, const uint8_t *sides, int count)
{
    for (int i = 0; i < count && i < 8; ++i) g->b->turn.gold[i] = w2c_bridgeWord(sides, (unsigned)(W2C_BRIDGE_SIDE * i));
}

void w2c_bridgeAiGoldOut(const W2cAiImage *g, uint8_t *sides, int count)
{
    for (int i = 0; i < count && i < 8; ++i) w2c_bridgePut(sides, (unsigned)(W2C_BRIDGE_SIDE * i), g->b->turn.gold[i]);
}

W2cAiImage *w2c_bridgeAssaultPlayerIn(int side, const uint8_t *ai, unsigned bytes)
{
    uint8_t record[W2C_AI_PLAYER_BYTES];
    W2cAiImage *g = w2c_bridgeAiReset();
    memset(record, 0, sizeof(record));
    memcpy(record, ai, bytes < W2C_AI_PLAYER_BYTES ? bytes : W2C_AI_PLAYER_BYTES);
    w2c_bridgeAiPlayerIn(g, side, record);
    g->b->rules.current_side = (int16_t)side;
    return g;
}

void w2c_bridgeAssaultPlayerOut(const W2cAiImage *g, int side, uint8_t *ai, unsigned bytes)
{
    uint8_t record[W2C_AI_PLAYER_BYTES];
    w2c_bridgeAiPlayerOut(g, side, record);
    memcpy(ai, record, bytes < W2C_AI_PLAYER_BYTES ? bytes : W2C_AI_PLAYER_BYTES);
}

void w2c_bridgeRoutesIn(W2cAssaultRoutes *routes, const uint8_t *table)
{
    for (unsigned i = 0; i < W2C_GAME_CITIES; ++i) {
        routes->reached[i] = w2c_bridgeWord(table, 2u * i) != 0;
        routes->cost[i] = w2c_bridgeWord(table, 200u + 2u * i);
    }
}

void w2c_bridgeRoutesOut(const W2cAssaultRoutes *routes, uint8_t *table, int expanded)
{
    for (int i = 0; i < W2C_GAME_CITIES; ++i) {
        w2c_bridgePut(table, 2u * (unsigned)i, routes->reached[i]);
        w2c_bridgePut(table, 200u + 2u * (unsigned)i, routes->cost[i]);
        if (i < expanded)
            w2c_bridgePut(table, 400u + 2u * (unsigned)i, routes->reached[i]);
    }
}
