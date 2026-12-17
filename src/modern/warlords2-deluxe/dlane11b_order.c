#include "dlane11b.h"
#include <string.h>

/* Deluxe 2.2.4 6e89:1243: ordering the selected army to x, y, testing the move and following it. */

/* Game-state segment: hidden-map word, city count and the 65-byte city records (x, y words, owner byte at +21). */
enum { L11B_HIDDEN = 0x124, L11B_CITY_COUNT = 0x157b, L11B_CITIES = 0x157d, L11B_CITY = 65, L11B_CITY_OWNER = 21 };
enum { L11B_CITY_MAX = 100, L11B_COSTS = 11, L11B_HEAD = 12 };

/* ds:0x7fd0 onwards: the move bonus and status words setMoveData copies (ds:0x7fe4, ds:0x7fe6). */
enum { L11B_BONUS = 0x14, L11B_STATUS = 0x16 };

/* The record block (abs:f000:0x3000, run-time e000:3000) and the original's move record on the checker's stack. */
enum { L11B_RECORD_OFF = 0x3000, L11B_RECORD_SEG = 0xe000, L11B_STACK_OFF = 0xfd26, L11B_STACK_SEG = 0xb200 };

typedef struct {
    L11BRoute route;
    W2DCity cities[L11B_CITY_MAX];
    int16_t costs[16];
    uint8_t *record;
    uint8_t **handle;
} L11BOrder;

static L11BOrder order;

/* setMoveMemory's 64 KB frame block (the original allocates it through 31de:029e and keeps its handle). */
static W2DMovementFrame *l11b_allocateFrame(void *context)
{
    L11BOrder *o = context;
    *o->handle = w2c_blockAlloc(0x10000);
    return (W2DMovementFrame *)*o->handle;
}

/* The scan runs as the original doScan (98d6:048c) on a copy of the move's head in the record block. */
static int16_t l11b_scan(void *context, W2DMove *move, int16_t pass)
{
    L11BOrder *o = context;
    l11b_wr16(o->record, (uint16_t)move->from.x);
    l11b_wr16(o->record + 2, (uint16_t)move->from.y);
    l11b_wr16(o->record + 4, (uint16_t)move->to.x);
    l11b_wr16(o->record + 6, (uint16_t)move->to.y);
    l11b_wr16(o->record + 8, (uint16_t)move->bonus);
    l11b_wr16(o->record + 10, (uint16_t)move->status);
    return W2D_CALL(w2d_l11_bDoScan)(o->record, pass);
}

static void l11b_openFinder(L11BOrder *o, const uint8_t *state, const uint8_t *tiles, const uint8_t *ready,
                            const uint8_t *costs, const uint8_t *legal, const uint8_t *random_map)
{
    W2DPathfinder *f = &o->route.finder;
    for (int i = 0; i < L11B_CITY_MAX; ++i) {
        const uint8_t *city = state + L11B_CITIES + L11B_CITY * i;
        o->cities[i].position.x = (int16_t)l11b_rd16(city);
        o->cities[i].position.y = (int16_t)l11b_rd16(city + 2);
        o->cities[i].owner = (int8_t)city[L11B_CITY_OWNER];
    }
    for (int i = 0; i < L11B_COSTS; ++i)
        o->costs[i] = (int16_t)l11b_rd16(costs + 2 * i);
    f->frame = (W2DMovementFrame *)*o->handle;
    f->ready = (int16_t)l11b_rd16(ready);
    f->table.tile_bytes = tiles;
    f->table.class_costs = o->costs;
    f->context = o;
    f->allocate_frame = l11b_allocateFrame;
    f->scan = l11b_scan;
    f->search.random_map = (int16_t)l11b_rd16(random_map);
    f->world.cities = o->cities;
    f->world.city_count = (int16_t)l11b_rd16(state + L11B_CITY_COUNT);
    f->world.hidden_map = (int16_t)l11b_rd16(state + L11B_HIDDEN);
    f->world.legality_set = (int16_t)l11b_rd16(legal);
    f->world.computer_controlled = W2D_CALL(w2d_l11_bComputerTurn)();
}

/* x, y and quiet as 6e89:1243 takes them. The army blocks are those of w2d_executeArmyRouteBlocks, with route_vars
 * the route length, index and affordable steps (ds:0x3335..0x3339). handle is the movement frame handle (ds:0x20dc),
 * ready ds:0x20de, costs the class movement costs (ds:0x123a), legal ds:0x21ea, random_map ds:0x20e0, end and points
 * the route preview (ds:0xa260, ds:0xa264) and record a 12-byte scratch block for the original doScan, restored after
 * the call (the original scans the move record on its stack). */
int16_t w2d_orderSelectedArmyBlocks(int16_t x, int16_t y, int16_t quiet, uint8_t *selected, uint8_t *g0, uint8_t *g1,
                                    uint8_t *g2, uint8_t *g3, uint8_t *g4, uint8_t *g5, uint8_t *g6, uint8_t *g7,
                                    const uint8_t *mode, const uint8_t *flags, uint8_t *vars, uint8_t *route_vars,
                                    uint8_t *occupants, uint8_t *tiles, uint8_t *state, const uint8_t *roads,
                                    uint8_t **handle, uint16_t segment, uint8_t *ready, const uint8_t *costs,
                                    uint8_t *legal, const uint8_t *random_map, uint8_t *end, uint8_t *points,
                                    uint8_t *record, uint8_t *record_far)
{
    const L11BRouteBlocks b = {selected, {g0, g1, g2, g3, g4, g5, g6, g7}, vars, route_vars + 4, occupants, tiles,
                               state, mode, flags, roads, segment};
    L11BOrder *o = &order;
    L11BRoute *r = &o->route;
    W2DArmyRoute *preview = &r->map.route;
    uint8_t saved[L11B_HEAD];
    w2d_l11b_routeLoad(r, &b);
    memset(o->cities, 0, sizeof(o->cities));
    o->record = record;
    o->handle = handle;
    memcpy(saved, record, sizeof(saved));
    l11b_openFinder(o, state, tiles, ready, costs, legal, random_map);
    r->orders.bonus = (int16_t)l11b_rd16(vars + L11B_BONUS);
    r->orders.status = (int16_t)l11b_rd16(vars + L11B_STATUS);
    preview->length = (int16_t)l11b_rd16(route_vars);
    preview->index = (int16_t)l11b_rd16(route_vars + 2);
    preview->end.x = (int16_t)l11b_rd16(end);
    preview->end.y = (int16_t)l11b_rd16(end + 2);
    for (int i = 0; i < W2D_PATH_LENGTH; ++i) {
        preview->points[i].x = (int16_t)l11b_rd16(points + 4 * i);
        preview->points[i].y = (int16_t)l11b_rd16(points + 4 * i + 2);
    }
    int16_t result = w2d_orderSelectedArmy(&r->orders, x, y, quiet);
    w2d_l11b_routeStore(r, &b);
    l11b_wr16(route_vars, (uint16_t)preview->length);
    l11b_wr16(route_vars + 2, (uint16_t)preview->index);
    l11b_wr16(end, (uint16_t)preview->end.x);
    l11b_wr16(end + 2, (uint16_t)preview->end.y);
    for (int i = 0; i < W2D_PATH_LENGTH; ++i) {
        l11b_wr16(points + 4 * i, (uint16_t)preview->points[i].x);
        l11b_wr16(points + 4 * i + 2, (uint16_t)preview->points[i].y);
    }
    l11b_wr16(ready, (uint16_t)r->finder.ready);
    l11b_wr16(legal, (uint16_t)r->finder.world.legality_set);
    memcpy(record, saved, sizeof(saved));
    /* doScan keeps the record's far address in ds:0x8d50; the original's record is on its stack at SS:BP-0xd8. */
    if (l11b_rd16(record_far) == L11B_RECORD_OFF && l11b_rd16(record_far + 2) == L11B_RECORD_SEG) {
        l11b_wr16(record_far, L11B_STACK_OFF);
        l11b_wr16(record_far + 2, L11B_STACK_SEG);
    }
    return result;
}
