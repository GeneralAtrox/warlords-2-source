#include "dlane12_a.h"

#include <string.h>

#include "movement.h"

/* The game-state segment 3ba8: side (0x110), hidden-map word (0x124), tile classes (0x710), city count (0x157b) and
   65-byte city records from 0x157d (x, y words, owner byte at +21). */
enum { SIDE = 0x110, HIDDEN = 0x124, CLASSES = 0x710, CITY_COUNT = 0x157b, CITIES = 0x157d,
       CITY_SIZE = 65, CITY_OWNER = 21, CITY_LIMIT = 100, MOVE_HEAD = 12, COST_WORDS = 11 };

typedef struct {
    W2DPathfinder state;
    W2DCity cities[CITY_LIMIT];
    int16_t costs[16];
    uint8_t *record;
    uint8_t **handle;
} Search;

static int16_t rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

static void write_head(uint8_t *record, const W2DMove *move)
{
    wr16(record, 0, move->from.x);
    wr16(record, 2, move->from.y);
    wr16(record, 4, move->to.x);
    wr16(record, 6, move->to.y);
    wr16(record, 8, move->bonus);
    wr16(record, 10, move->status);
}

/* setMoveMemory's 64 KB frame block (the original allocates it through 31de:029e and keeps its handle). */
static W2DMovementFrame *allocate_frame(void *context)
{
    Search *s = context;
    *s->handle = w2c_blockAlloc(0x10000);
    return (W2DMovementFrame *)*s->handle;
}

/* The scan runs as the original doScan (98d6:048c) on the DOS move record and the scan globals. */
static int16_t scan(void *context, W2DMove *move, int16_t pass)
{
    Search *s = context;
    write_head(s->record, move);
    return W2D_CALL(w2d_l12_aDoScan)(s->record, pass);
}

/* 2.2.4 98d6:0139: record is the far move record (from, to, bonus, status words; the far path pointer at +12 is
   passed as path), handle the frame handle (ds:0x20dc), ready ds:0x20de, state the game-state segment 3ba8, tiles the
   tile segment 2dc1, flags the visibility bytes of segment 297d, costs the class movement costs (ds:0x123a), legal
   the legality flag (ds:0x21ea) and random_map ds:0x20e0. The computer-player test is the original 654d:0a84. */
int16_t w2d_testMovementBlocks(uint8_t *record, uint8_t *path, uint8_t **handle, uint8_t *ready, const uint8_t *state,
                               const uint8_t *tiles, const uint8_t *flags, const uint8_t *costs, uint8_t *legal,
                               const uint8_t *random_map)
{
    static Search s;
    W2DMove move;
    memset(&s, 0, sizeof s);
    for (int i = 0; i < CITY_LIMIT; ++i) {
        const uint8_t *city = state + CITIES + CITY_SIZE * i;
        s.cities[i].position.x = rd16(city, 0);
        s.cities[i].position.y = rd16(city, 2);
        s.cities[i].owner = (int8_t)city[CITY_OWNER];
    }
    for (int i = 0; i < COST_WORDS; ++i)
        s.costs[i] = rd16(costs, 2u * (uint32_t)i);
    s.record = record;
    s.handle = handle;
    s.state.frame = (W2DMovementFrame *)*handle;
    s.state.ready = rd16(ready, 0);
    s.state.table.tile_bytes = tiles;
    s.state.table.tile_classes = (const int8_t *)(state + CLASSES);
    s.state.table.class_costs = s.costs;
    s.state.context = &s;
    s.state.allocate_frame = allocate_frame;
    s.state.scan = scan;
    s.state.search.random_map = rd16(random_map, 0);
    s.state.world.map_flags = flags;
    s.state.world.cities = s.cities;
    s.state.world.city_count = rd16(state, CITY_COUNT);
    s.state.world.side = rd16(state, SIDE);
    s.state.world.hidden_map = rd16(state, HIDDEN);
    s.state.world.legality_set = rd16(legal, 0);
    s.state.world.computer_controlled = W2D_CALL(w2d_l12_aComputer)();
    memset(&move, 0, sizeof move);
    move.from.x = rd16(record, 0);
    move.from.y = rd16(record, 2);
    move.to.x = rd16(record, 4);
    move.to.y = rd16(record, 6);
    move.bonus = rd16(record, 8);
    move.status = rd16(record, 10);
    memcpy(move.path, path, W2D_PATH_LENGTH);
    int16_t result = w2d_testMovement(&s.state, &move);
    write_head(record, &move);
    memcpy(path, move.path, W2D_PATH_LENGTH);
    wr16(ready, 0, s.state.ready);
    wr16(legal, 0, s.state.world.legality_set);
    return result;
}
