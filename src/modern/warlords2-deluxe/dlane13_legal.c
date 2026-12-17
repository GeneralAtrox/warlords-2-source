#include "dlane13.h"

#include <string.h>

#include "movement.h"

enum { COST_WORDS = 16, COSTS = 11, TILE_SEGMENT = 0x10000, TILE_BLOCK = 0x8c00, STATE_IN_TILES = 0xde70,
       STATE_BLOCK = TILE_SEGMENT - STATE_IN_TILES };

typedef struct {
    W2DPathfinder state;
    W2DCity cities[L13_CITY_LIMIT];
    int16_t costs[COST_WORDS], random_costs[COST_WORDS];
    const uint8_t *cost_block;
    uint8_t **handle;
    uint8_t *work, *scan_radius;
    int scanned;
} Map;

static void read_costs(int16_t *costs, const uint8_t *block)
{
    for (int i = 0; i < COSTS; ++i)
        costs[i] = l13_rd16(block, 2u * (uint32_t)i);
}

/* The parts of the DOS game state the live pathfinder reads. The computer-turn test is the original 654d:0a84: the
   side's level word is 1, or the word at ds:0xb20 (autoplay here) is set. */
static void bind(Map *m, const uint8_t *state, const uint8_t *tiles, const uint8_t *costs)
{
    W2DMovementWorld *world = &m->state.world;
    memset(m, 0, sizeof *m);
    for (int i = 0; i < L13_CITY_LIMIT; ++i) {
        const uint8_t *city = state + L13_CITIES + L13_CITY_SIZE * i;
        m->cities[i].position.x = l13_rd16(city, 0);
        m->cities[i].position.y = l13_rd16(city, 2);
        m->cities[i].owner = (int8_t)city[21];
    }
    m->cost_block = costs;
    read_costs(m->costs, costs);
    m->state.table.tile_bytes = tiles;
    m->state.table.tile_classes = (const int8_t *)(state + L13_CLASSES);
    m->state.table.class_costs = m->costs;
    m->state.context = m;
    world->cities = m->cities;
    world->city_count = l13_rd16(state, L13_CITY_COUNT);
    world->side = l13_rd16(state, L13_SIDE);
    world->hidden_map = l13_rd16(state, L13_HIDDEN);
}

static int16_t computer_turn(const uint8_t *state, const uint8_t *autoplay)
{
    uint16_t side = (uint16_t)l13_rd16(state, L13_SIDE);
    return l13_rd16(state, L13_LEVELS + 2u * side) == 1 || l13_rd16(autoplay, 0);
}

static void read_head(W2DMove *move, const uint8_t *record)
{
    memset(move, 0, sizeof *move);
    move->from.x = l13_rd16(record, 0);
    move->from.y = l13_rd16(record, 2);
    move->to.x = l13_rd16(record, 4);
    move->to.y = l13_rd16(record, 6);
    move->bonus = l13_rd16(record, 8);
    move->status = l13_rd16(record, 10);
}

/* 2.2.4 98d6:15a8 */
void w2d_resetLegalBlocks(const uint8_t *record, int16_t setup, uint8_t *frame, const uint8_t *state,
                          const uint8_t *tiles, const uint8_t *costs, uint8_t *legal, const uint8_t *random_map,
                          const uint8_t *autoplay)
{
    static Map m;
    W2DMove move;
    bind(&m, state, tiles, costs);
    read_head(&move, record);
    m.state.frame = (W2DMovementFrame *)frame;
    m.state.search.random_map = l13_rd16(random_map, 0);
    m.state.world.legality_set = l13_rd16(legal, 0);
    m.state.world.computer_controlled = computer_turn(state, autoplay);
    w2d_resetLegal(&m.state, &move, setup);
    l13_wr16(legal, 0, m.state.world.legality_set);
}

/* 2.2.4 98d6:133f */
void w2d_setLegalBlocks(const uint8_t *record, int16_t distance, uint8_t *frame, const uint8_t *state,
                        const uint8_t *tiles, const uint8_t *flags, const uint8_t *costs, uint8_t *legal,
                        const uint8_t *random_map, const uint8_t *autoplay)
{
    static Map m;
    W2DMove move;
    bind(&m, state, tiles, costs);
    read_head(&move, record);
    m.state.frame = (W2DMovementFrame *)frame;
    m.state.search.random_map = l13_rd16(random_map, 0);
    m.state.world.map_flags = flags;
    m.state.world.legality_set = l13_rd16(legal, 0);
    m.state.world.computer_controlled = computer_turn(state, autoplay);
    w2d_setLegal(&m.state, &move, distance);
    l13_wr16(legal, 0, m.state.world.legality_set);
}

/* setMoveMemory's 64 KB frame block (31de:029e). */
static W2DMovementFrame *allocate_frame(void *context)
{
    Map *m = context;
    *m->handle = w2c_blockAlloc(0x10000);
    return (W2DMovementFrame *)*m->handle;
}

/* 7d09:006a resets the class costs (ds:0x123a) from their defaults and, in a random scenario, its terrain file. */
static void refresh_costs(void *context)
{
    Map *m = context;
    W2D_CALL(w2d_l13_refreshCosts)();
    read_costs(m->costs, m->cost_block);
}

/* 2.2.4 98d6:177c. The port-city test of a city on the map's edge reads one square outside the map: before the tile
   segment's start the original wraps to its end, which is the game-state segment (2dc1:de70 is 3ba8:0000), and below
   the last row it reads the army table. tile_segment holds those parts of the 64 KB segment. */
void w2d_setTerrainBlocks(int16_t player, int16_t forced, uint8_t **handle, uint8_t *ready, const uint8_t *state,
                          const uint8_t *tiles, const uint8_t *flags, const uint8_t *costs,
                          const uint8_t *random_costs, uint8_t *terrain_player, uint8_t *random_map)
{
    static Map m;
    static uint8_t tile_segment[TILE_SEGMENT];
    memcpy(tile_segment, tiles, TILE_BLOCK);
    memcpy(tile_segment + STATE_IN_TILES, state, STATE_BLOCK);
    bind(&m, state, tile_segment, costs);
    read_costs(m.random_costs, random_costs);
    m.handle = handle;
    m.state.frame = (W2DMovementFrame *)*handle;
    m.state.ready = l13_rd16(ready, 0);
    m.state.allocate_frame = allocate_frame;
    m.state.search.random_map = l13_rd16(random_map, 0);
    m.state.world.map_flags = flags;
    m.state.world.random_costs = m.random_costs;
    m.state.world.terrain_player = l13_rd16(terrain_player, 0);
    m.state.world.refresh_costs = refresh_costs;
    w2d_setTerrain(&m.state, player, forced);
    l13_wr16(ready, 0, m.state.ready);
    l13_wr16(terrain_player, 0, m.state.world.terrain_player);
    l13_wr16(random_map, 0, m.state.search.random_map);
}

static void write_work(uint8_t *work, const W2DMove *move)
{
    l13_wr16(work, 0, move->from.x);
    l13_wr16(work, 2, move->from.y);
    l13_wr16(work, 4, move->to.x);
    l13_wr16(work, 6, move->to.y);
    l13_wr16(work, 8, move->bonus);
    l13_wr16(work, 10, move->status);
}

/* The scan runs as the original doScan (98d6:048c): its other scan globals have no live field. */
static int16_t scan(void *context, W2DMove *move, int16_t pass)
{
    Map *m = context;
    write_work(m->work, move);
    m->scanned = 1;
    l13_wr16(m->scan_radius, 0, m->state.scan_radius);
    return W2D_CALL(w2d_l13_doScan)(m->work, pass);
}

/* work is the move record in the original's stack frame (bp-0xd8); doScan leaves its address in ds:0x8d50. When no
   scan runs the live function shows nothing of its record, and work gets the arguments. */
/* 2.2.4 98d6:25e8 */
void w2d_scanThisArmyLocBlocks(int16_t radius, int16_t x, int16_t y, int16_t status, int16_t bonus, uint8_t *work,
                               uint8_t **handle, uint8_t *ready, const uint8_t *state, const uint8_t *tiles,
                               const uint8_t *flags, const uint8_t *costs, uint8_t *legal,
                               const uint8_t *random_map, const uint8_t *autoplay, uint8_t *scan_radius)
{
    static Map m;
    bind(&m, state, tiles, costs);
    m.handle = handle;
    m.work = work;
    m.state.frame = (W2DMovementFrame *)*handle;
    m.state.ready = l13_rd16(ready, 0);
    m.state.allocate_frame = allocate_frame;
    m.state.scan = scan;
    m.state.search.random_map = l13_rd16(random_map, 0);
    m.state.world.map_flags = flags;
    m.state.world.legality_set = l13_rd16(legal, 0);
    m.state.world.computer_controlled = computer_turn(state, autoplay);
    m.scan_radius = scan_radius;
    m.state.scan_radius = l13_rd16(scan_radius, 0);
    w2d_scanThisArmyLoc(&m.state, radius, x, y, status, bonus);
    if (!m.scanned) {
        W2DMove move = { { x, y }, { x, y }, (int16_t)(bonus | 16), status, { 0 } };
        write_work(work, &move);
    }
    l13_wr16(scan_radius, 0, m.state.scan_radius);
    l13_wr16(ready, 0, m.state.ready);
    l13_wr16(legal, 0, m.state.world.legality_set);
}
