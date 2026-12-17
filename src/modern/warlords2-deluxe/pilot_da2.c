#include "pilot_da2.h"

#include <string.h>

#include "map_display.h"
#include "movement.h"

enum { ROUTES = W2D_MAP_WIDTH * W2D_MAP_HEIGHT, MOVE_HEAD = 12 };

static uint16_t word16(const uint8_t *block, uint32_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void put_word16(uint8_t *block, uint32_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

static void read_move(W2DMove *move, const uint8_t *record)
{
    memset(move, 0, sizeof *move);
    for (int i = 0; i < 2; ++i) {
        (&move->from.x)[i] = (int16_t)word16(record, 2u * (uint32_t)i);
        (&move->to.x)[i] = (int16_t)word16(record, 4 + 2u * (uint32_t)i);
    }
    move->bonus = (int16_t)word16(record, 8);
    move->status = (int16_t)word16(record, 10);
}

/* 2.2.4 98d6:033f (2.2.6 9901:033f): the move record (words from, to, bonus, status; the far pointer to the path
   buffer at +12 is passed as path), the tile rows, the class table (4a4b:0x710) and the movement cost words (ds:0x123a). */
int16_t w2d_setShortDistBlocks(const uint8_t *move, uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                               const uint8_t *costs)
{
    W2DMove m;
    read_move(&m, move);
    int16_t from = (int8_t)classes[tiles[(uint16_t)(m.from.y * 0xe0 + m.from.x * 2)]];
    int16_t to = (int8_t)classes[tiles[(uint16_t)(m.to.y * 0xe0 + m.to.x * 2)]];
    int16_t cost = (int16_t)word16(costs, (uint16_t)(2 * to));
    int16_t result = w2d_setShortDist(&m, from, to, cost);
    if (result)
        path[0] = m.path[0];
    return result;
}

/* 2.2.4 98d6:16fc (2.2.6 9901:16fc): the frame (terrain bytes from the handle ds:0x20dc, locked through ds:0x8d68),
   the city table of 4a4b from 0x157d (x, y words in 65-byte records) and the cost word of class 10 (ds:0x124e). */
void w2d_resetCityBlocks(uint8_t *frame, const uint8_t *cities, const uint8_t *cost, int16_t city, int16_t setup)
{
    static W2DPathfinder state;
    static W2DCity list[100];
    static int16_t class_costs[16];
    memset(&state, 0, sizeof state);
    for (int i = 0; i < 100; ++i) {
        list[i].position.x = (int16_t)word16(cities, 65u * (uint32_t)i);
        list[i].position.y = (int16_t)word16(cities, 65u * (uint32_t)i + 2);
        list[i].owner = 0;
    }
    class_costs[10] = (int16_t)word16(cost, 0);
    state.frame = (W2DMovementFrame *)frame;
    state.world.cities = list;
    state.table.class_costs = class_costs;
    w2d_resetCity(&state, city, setup);
}

/* 2.2.4 98d6:1fc0 (2.2.6 9901:1fc0): route slot `slot` of the frame's cache (frame + 0x4440, 214 bytes a slot) against
   the move record; on a hit the rest of the slot's path goes to the move's path buffer. */
int16_t w2d_checkThisStoreBlocks(uint8_t *frame, const uint8_t *move, uint8_t *path, int16_t slot)
{
    W2DMove m;
    read_move(&m, move);
    memset(m.path, W2D_PATH_END, sizeof m.path);
    W2DRouteCache *cache = (W2DRouteCache *)(frame + ROUTES);
    int16_t start = w2d_onStorePath(cache, m.from, (unsigned)slot);
    int16_t result = w2d_checkThisStore(cache, &m, (unsigned)slot);
    if (result)
        memcpy(path, m.path, W2D_PATH_LENGTH - (unsigned)start);
    return result;
}

/* 2.2.4 98d6:2639 (2.2.6 9901:2639): with the movement memory ready (word ds:0x20de) the frame is locked and its
   pointer returned; the original's result is that pointer's offset in the segment. */
int16_t w2d_lockMapSystemBlocks(uint8_t *frame, const uint8_t *ready)
{
    static W2DPathfinder state;
    memset(&state, 0, sizeof state);
    state.ready = (int16_t)word16(ready, 0);
    state.frame = (W2DMovementFrame *)frame;
    return (int16_t)((uint8_t *)w2d_lockMapSystem(&state) - frame);
}

static void sweep_state(W2DScanState *s, const uint8_t *active, const uint8_t *limit, const uint8_t *reached,
                        const uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty)
{
    memset(s, 0, sizeof *s);
    s->active.high.y = (int16_t)word16(active, 0);
    s->active.high.x = (int16_t)word16(active, 2);
    s->active.low.y = (int16_t)word16(active, 4);
    s->active.low.x = (int16_t)word16(active, 6);
    s->limit.low.y = (int16_t)word16(limit, 0);
    s->limit.low.x = (int16_t)word16(limit, 2);
    s->limit.high.y = (int16_t)word16(limit, 4);
    s->limit.high.x = (int16_t)word16(limit, 6);
    s->reached = (int16_t)word16(reached, 0);
    s->scanned = (int16_t)word16(scanned, 0);
    s->random_map = (int16_t)word16(random_map, 0);
    s->port_penalty = (int16_t)word16(penalty, 0);
}

/* 2.2.4 98d6:0883 and 98d6:1090 (2.2.6 9901:0883 and 9901:1090; ds offsets here are 2.2.6, 2.2.4 is 0x90 lower, e.g.
   window ds:0x8d48): `reached` is the destination flag (2.2.4 ds:0x8d5c), `scanned` the progress flag (0x8d64). The scan window (ds:0x8dd8: high y, high x, low y,
   low x), the clip (ds:0x8de4: low y, low x, high y, high x), the move (ds:0x8de0, a far pointer to the record),
   the destination and progress flags (ds:0x8dec, 0x8df4), the random-map flag (ds:0x216a) and the port penalty
   (ds:0x216c); frame is the whole movement frame (terrain, route cache, weights). */
static void sweep_blocks(int fourth, uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move)
{
    W2DScanState s;
    W2DMove m;
    sweep_state(&s, active, limit, reached, scanned, random_map, penalty);
    read_move(&m, move);
    if (fourth)
        w2d_trySweep4(&s, (W2DMovementFrame *)frame, &m);
    else
        w2d_trySweep1(&s, (W2DMovementFrame *)frame, &m);
    put_word16(reached, 0, (uint16_t)s.reached);
    put_word16(scanned, 0, (uint16_t)s.scanned);
}

void w2d_trySweep1Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move)
{
    sweep_blocks(0, frame, active, limit, reached, scanned, random_map, penalty, move);
}

void w2d_trySweep4Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move)
{
    sweep_blocks(1, frame, active, limit, reached, scanned, random_map, penalty, move);
}

/* The map viewport as the original keeps it (4a4b:0x175): words top y, left x, bottom y, right x. */
static void read_viewport(W2DMapViewport *view, const uint8_t *state)
{
    view->bounds.low.y = (int16_t)word16(state, 0x175);
    view->bounds.low.x = (int16_t)word16(state, 0x177);
    view->bounds.high.y = (int16_t)word16(state, 0x179);
    view->bounds.high.x = (int16_t)word16(state, 0x17b);
}

/* 2.2.4 bb3d:1c55 (2.2.6 bb69:1c55): refreshes the 9 x 9 fog cache (ds:0x9cd5, counter ds:0x9cd4) when the hidden map
   word (3ba8:0x124) is set. The road bytes (297d) carry the visibility bits; bit 7 stands in for bit 5 when
   either flag byte (ds:0x2f6e, ds:0xae) is set. The original reads its fog sprite table (ds:0x32c5) from the
   data segment; the rebuilt function works the same sprites out. */
void w2d_updateFogTilesBlocks(int16_t x, int16_t y, const uint8_t *state, const uint8_t *roads,
                              const uint8_t *flag_a, const uint8_t *flag_b, uint8_t *counter)
{
    static W2DMapViewport view;
    memset(&view, 0, sizeof view);
    read_viewport(&view, state);
    view.hidden_map = word16(state, 0x124) != 0;
    view.roads = roads;
    view.visibility_bit = (flag_a[0] || flag_b[0]) ? 0x80 : 0x20;
    view.hidden_count = counter[0];
    for (int i = 0; i < 81; ++i)
        view.fog[i / 9][i % 9] = counter[1 + i];
    w2d_updateFogTiles(&view, x, y);
    counter[0] = view.hidden_count;
    for (int i = 0; i < 81; ++i)
        counter[1 + i] = view.fog[i / 9][i % 9];
}

/* 2.2.4 bb3d:2d34 (2.2.6 bb69:2d34): display is the 669-byte buffer the argument points at, state the game-state
   segment 3ba8 (viewport 0x175, per-side unit ranks 0x60b), tiles the tile segment 2dc1. */
void w2d_initializeMapSquaresBlocks(uint8_t *display, const uint8_t *state, const uint8_t *tiles)
{
    static W2DMapViewport view;
    static W2DMapContents world;
    static W2DMapDisplay shown;
    memset(&view, 0, sizeof view);
    memset(&world, 0, sizeof world);
    read_viewport(&view, state);
    view.tiles = tiles;
    world.state = state;
    memcpy(&shown, display, sizeof shown);
    w2d_initializeMapSquares(&view, &world, &shown);
    memcpy(display, &shown, sizeof shown);
}

/* 2.2.4 bb3d:34ac (2.2.6 bb69:34ac): the 22 map items (state + 0xcff, 29 bytes each) against the viewport, and the
   road bytes (297d) for the planted-standard bit. */
void w2d_constructItemDisplayDataBlocks(uint8_t *display, const uint8_t *state, const uint8_t *roads)
{
    static W2DMapViewport view;
    static W2DMapContents world;
    static W2DMapDisplay shown;
    memset(&view, 0, sizeof view);
    memset(&world, 0, sizeof world);
    read_viewport(&view, state);
    view.roads = roads;
    world.state = state;
    memcpy(&shown, display, sizeof shown);
    w2d_constructItemDisplayData(&view, &world, &shown);
    memcpy(display, &shown, sizeof shown);
}
