/* Comparison library only: see image_bridge_g4.h. */
#include "image_bridge_g4.h"
#include "pilot_a.h"
#include <string.h>

typedef char cache_is_4280[sizeof(W2cPathCache) == 4280 ? 1 : -1];
typedef char weights_are_34944[sizeof(((W2cBridge *)0)->weights) == 34944 ? 1 : -1];

static int16_t move_cost[12], random_cost[12];

static void words12(int16_t *out, const uint8_t *in, int count)
{
    for (int i = 0; i < 12; ++i) out[i] = i < count ? w2c_bridgeWord(in, 2u * (unsigned)i) : 0;
}

void w2c_g4In(W2cBridge *b, const W2cG4Image *g)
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
    if (g->tiles) w2c_bridgeMapIn(b, g->tiles, W2C_MAP_HEIGHT);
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

void w2c_g4Out(const W2cBridge *b, const W2cG4Image *g)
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

void w2c_g4MoveIn(W2cMove *move, const uint8_t *record, const uint8_t *path, unsigned path_bytes)
{
    memset(move, 0, sizeof(*move));
    move->from = w2c_bridgePoint(record, 0);
    move->to = w2c_bridgePoint(record, 4);
    move->bonus = w2c_bridgeWord(record, 8);
    move->status = w2c_bridgeWord(record, 10);
    if (path) memcpy(move->path, path, path_bytes);
}

void w2c_g4MoveOut(const W2cMove *move, uint8_t *record, uint8_t *path, unsigned path_bytes)
{
    if (record) {
        w2c_bridgePutPoint(record, 0, move->from);
        w2c_bridgePutPoint(record, 4, move->to);
        w2c_bridgePut(record, 8, move->bonus);
        w2c_bridgePut(record, 10, move->status);
    }
    if (path) memcpy(path, move->path, path_bytes);
}

static W2cG4Image *host_image;
static uint8_t **host_handle[3], **host_lock[3];
static unsigned host_requests;

void w2c_g4Lock(uint8_t **handle[3], uint8_t **lock[3], unsigned first, unsigned last)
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
    w2c_g4Lock(host_handle, host_lock, 0, 1);
    w2c_setLegal(m, move, distance);
}

void w2c_g4Host(W2cBridge *b, W2cG4Image *image, uint8_t **handle[3], uint8_t **lock[3])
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

static W2cComputer computer;
static W2cCombat combat;
static W2cNewWorld world_map;
static uint8_t city_table[2 + W2C_BRIDGE_CITY * W2C_GAME_CITIES];

W2cTurn *w2c_g4Turn(W2cBridge *b, const uint8_t *unit_records)
{
    memset(&computer, 0, sizeof(computer));
    memset(&combat, 0, sizeof(combat));
    memset(&world_map, 0, sizeof(world_map));
    combat.cities = b->cities;
    computer.combat = &combat;
    computer.unit_records = unit_records;
    computer.city_defence = b->defence;
    b->turn.computer = &computer;
    b->turn.world_map = &world_map;
    return &b->turn;
}

void w2c_g4CitiesIn(W2cBridge *b, const uint8_t *count_word, const uint8_t *records, int n)
{
    if (n > W2C_GAME_CITIES) n = W2C_GAME_CITIES;
    memset(city_table, 0, sizeof(city_table));
    memcpy(city_table + 2, records, (size_t)n * W2C_BRIDGE_CITY);
    w2c_bridgePut(city_table, 0, count_word ? w2c_bridgeWord(count_word, 0) : (int16_t)n);
    w2c_bridgeCitiesIn(b, city_table);
    memcpy(world_map.region, b->region, sizeof(world_map.region));
}

void w2c_g4CitiesOut(W2cBridge *b, uint8_t *records, int n)
{
    if (n > W2C_GAME_CITIES) n = W2C_GAME_CITIES;
    memcpy(b->region, world_map.region, sizeof(b->region));
    w2c_bridgeCitiesOut(b, city_table);
    memcpy(records, city_table + 2, (size_t)n * W2C_BRIDGE_CITY);
}

void w2c_g4TilesOut(const W2cBridge *b, uint8_t *tiles)
{
    for (int i = 0; i < W2C_GAME_CELLS; ++i) w2c_bridgePut(tiles, 2u * (unsigned)i, (int16_t)b->tiles[i]);
}
