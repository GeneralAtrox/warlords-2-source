#include "pilot_dc.h"

#include <stdlib.h>
#include <string.h>

#include "army.h"
#include "computer_cities.h"
#include "computer_hero.h"
#include "computer_neutral.h"
#include "computer_site.h"
#include "orders.h"
#include "palette_cycle.h"
#include "production.h"
#include "saved_player.h"

enum { CITY_RECORD = 65, CITY_TABLE = 0x157d, ARMY_RECORD = 22, ARMY_BASE = 0x8880, SEG_ARMIES = 0x2c64,
       PRIORITIES = 0x60b, CLASSES = 0x710 };

static int16_t word16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void put_word16(uint8_t *block, uint32_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* A turn-model session over the original blocks: side, city table and count from the game-state segment, the
   terrain class table at 4a4b:0x710 and the tile map. Only the fields the rebuilt functions read are set. */
typedef struct {
    W2DSavedCitySession s;
    W2DSavedPlayer player;
    W2DCity list[100];
    W2DComputerPlan plans[8];
} Fake;

static Fake *fake_open(const uint8_t *state, const uint8_t *tiles)
{
    Fake *f = calloc(1, sizeof(Fake));
    int16_t count = word16(state, 0x157b);
    if (count < 0 || count > 100)
        count = 0;
    f->s.player = &f->player;
    f->player.state = (uint8_t *)state;
    f->player.plans = f->plans;
    f->s.world.side = word16(state, 0x110);
    f->s.game.cities = (W2DCityRecord *)(state + CITY_TABLE);
    f->s.game.city_count = count;
    f->s.game.movement_cities = f->list;
    for (int i = 0; i < 100; ++i) { /* The original reads records past the count too. */
        const uint8_t *record = state + CITY_TABLE + CITY_RECORD * i;
        f->list[i].position.x = word16(record, 0);
        f->list[i].position.y = word16(record, 2);
        f->list[i].owner = (int8_t)record[21];
    }
    f->player.finder.table.tile_classes = (const int8_t *)(state + CLASSES);
    f->s.map.finder = &f->player.finder;
    f->s.map.tiles = (uint8_t *)tiles;
    return f;
}

/* 2.2.4 253f:0a9b (2.2.6 23e2:0a99): the slot table is at ds:0x35d2 (60-byte slots, the enabled byte after the eighth). */
void w2d_xAddGroupColorCycleBlocks(uint8_t *cycles, int16_t first, int16_t length, int8_t delay)
{
    W2DPaletteCycles c;
    memset(&c, 0, sizeof(c));
    memcpy(&c, cycles, 481);
    w2d_xAddGroupColorCycle(&c, first, length, delay);
    memcpy(cycles, &c, 481);
}

/* 2.2.4 654d:048f (2.2.6 6576:048f): no arguments. The plan is the block behind ds:0xbac, postures the eight words at ds:0x7dc2.
   The helper 91cd:2f0b it calls returns the turn word (4a4b:0x135), at least 1. */
void w2d_updateComputerCityPosturesBlocks(const uint8_t *state, uint8_t *plan, uint8_t *postures)
{
    Fake *f = fake_open(state, NULL);
    int16_t turn = word16(state, 0x135);
    f->s.turn = turn < 2 ? 1 : turn;
    for (int i = 0; i < 8; ++i)
        f->player.computer_posture[i] = word16(postures, 2 * i);
    memcpy(f->plans, plan, sizeof(W2DComputerPlan));
    w2d_updateComputerCityPostures(&f->s, f->plans);
    memcpy(plan, f->plans, sizeof(W2DComputerPlan));
    for (int i = 0; i < 8; ++i)
        put_word16(postures, 2 * i, (uint16_t)f->player.computer_posture[i]);
    free(f);
}

/* 2.2.4 7582:0b32 (2.2.6 75ab:0b32): attributes are the 29 six-byte unit records at ds:0x8160 (2.2.6 0x81f0), tiles
   the 2.2.4 tile segment 2dc1, plan the record behind the far pointer ds:0xb22. */
void w2d_markFlyerProductionBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *attributes,
                                   uint8_t *plan)
{
    Fake *f = fake_open(state, tiles);
    memcpy(f->player.attributes, attributes, sizeof(f->player.attributes));
    memcpy(f->plans, plan, sizeof(W2DComputerPlan));
    w2d_markFlyerProduction(&f->s, f->plans);
    memcpy(plan, f->plans, sizeof(W2DComputerPlan));
    free(f);
}

/* 2.2.4 6fc5:0a18 (2.2.6 6fee:0a18): routes is the block behind the far pointer ds:0x7dbe (6 bytes of city ids for each city, the
   distances 600 bytes on), en_route the caller's far array. */
int16_t w2d_findUnassignedNeutralCityBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *plan,
                                            const uint8_t *routes, int16_t city, const uint8_t *en_route)
{
    Fake *f = fake_open(state, tiles);
    f->s.world.side = 0;
    memcpy(f->plans, plan, sizeof(W2DComputerPlan));
    memcpy(f->player.city_routes, routes, sizeof(f->player.city_routes));
    int16_t result = w2d_findUnassignedNeutralCity(&f->s, city, en_route);
    free(f);
    return result;
}

static uint32_t army_pointer(int index, uint16_t segment)
{
    return index < 0 ? 0 : (uint32_t)segment << 16 | (uint32_t)(ARMY_BASE + ARMY_RECORD * index);
}

/* The turn-model army map over the army records of the tile segment's army bank. */
static void map_open(W2DArmyMap *map, const uint8_t *state, const uint8_t *armies)
{
    int16_t count = word16(state, 0x181);
    memset(map, 0, sizeof(*map));
    map->armies = (W2DArmy *)armies;
    map->army_count = count < 0 ? 0 : count;
}

/* 2.2.4 76ab:0087 (2.2.6 76d4:0087): state holds the army count (0x181) and the priority table (0x60b); occupants
   is the eight far pointers at ds:0x8008 (2.2.6 0x8098). segment is the tile segment the far pointers name (real
   0x2dc1 in 2.2.4, 0x2c64 in 2.2.6). Returns the far pointer the original returns in DX:AX. */
uint32_t w2d_collectArmiesAtSegBlocks(const uint8_t *state, const uint8_t *armies, int16_t x, int16_t y,
                                      int16_t *count, uint8_t *occupants, uint16_t segment)
{
    W2DArmyMap map;
    W2DArmyOrders orders;
    map_open(&map, state, armies);
    memset(&orders, 0, sizeof(orders));
    orders.map = &map;
    orders.army_priorities = (const int8_t *)(state + PRIORITIES);
    W2DArmy *best = w2d_collectArmiesAt(&orders, x, y, count);
    for (int i = 0; i < 8; ++i) {
        uint32_t at = orders.occupants[i] ? army_pointer((int)(orders.occupants[i] - map.armies), segment) : 0;
        put_word16(occupants, 4 * i, (uint16_t)at);
        put_word16(occupants, 4 * i + 2, (uint16_t)(at >> 16));
    }
    return best ? army_pointer((int)(best - map.armies), segment) : 0;
}

/* The 2.2.6 form, used by the callers proven against 2.2.6 (tile segment 3c64 as 2c64 real). */
uint32_t w2d_collectArmiesAtBlocks(const uint8_t *state, const uint8_t *armies, int16_t x, int16_t y,
                                   int16_t *count, uint8_t *occupants)
{
    return w2d_collectArmiesAtSegBlocks(state, armies, x, y, count, occupants, SEG_ARMIES);
}

/* The original reads slot 1 of its stack bitmap uninitialised; the checker's stack leaves it non-zero. */
static int slot_one_set(void *context)
{
    (void)context;
    return 1;
}

/* 2.2.4 76ab:0f3c (2.2.6 76d4:0f3c): no arguments; the original also reads slot 1 of its stack bitmap uninitialised. */
int w2d_nextArmyMissionGroupBlocks(const uint8_t *state, const uint8_t *armies)
{
    Fake *f = fake_open(state, NULL);
    map_open(&f->s.map, state, armies);
    f->s.map.finder = NULL;
    w2d_bindArmyMissionScratch(&f->s, slot_one_set, NULL);
    int result = w2d_nextArmyMissionGroup(&f->s, 1);
    free(f);
    return result;
}

/* 2.2.4 ab5f:05e3 (2.2.6 ab8a:05e3): the cursor is the two words at ds:0x2866 (2.2.6 0x28f0); the result is a far
   pointer into the tile segment (segment) to the army record. */
uint32_t w2d_findNextStandingArmyBlocks(const uint8_t *state, const uint8_t *armies, uint8_t *cursor,
                                        uint16_t segment)
{
    W2DArmyMap map;
    W2DPoint at = { word16(cursor, 0), word16(cursor, 2) };
    map_open(&map, state, armies);
    int16_t found = w2d_findNextStandingArmy(&map, (int8_t)word16(state, 0x110), &at);
    put_word16(cursor, 0, (uint16_t)at.x);
    put_word16(cursor, 2, (uint16_t)at.y);
    return army_pointer(found, segment);
}

/* 2.2.4 9eb8:0b00 (2.2.6 9ee3:0b00) with its random-search flag 0: tries the four squares of the city's footprint,
   counting the armies on each through 76ab:0087, whose last call leaves the occupant table. segment is the tile
   segment the occupant far pointers name (0x2dc1 in 2.2.4). */
uint8_t w2d_findOpenCitySquareBlocks(const uint8_t *state, const uint8_t *armies, uint8_t *occupants,
                                     int16_t city, int16_t *x, int16_t *y, uint16_t segment)
{
    W2DArmyMap map;
    W2DPoint at = { 0, 0 };
    int16_t count;
    const uint8_t *record = state + CITY_TABLE + CITY_RECORD * city;
    map_open(&map, state, armies);
    int found = w2d_findOpenCitySquare(&map, record, &at);
    int last = found ? (at.y - word16(record, 2)) * 2 + (at.x - word16(record, 0)) : 3;
    w2d_collectArmiesAtSegBlocks(state, armies, (int16_t)(word16(record, 0) + (last & 1)),
                                 (int16_t)(word16(record, 2) + (last >> 1)), &count, occupants, segment);
    if (found) {
        *x = at.x;
        *y = at.y;
    }
    return (uint8_t)found;
}

/* 2.2.4 9789:0bd2 (2.2.6 97b4:0bd2): the preview lives in separate globals: end (ds:0xa260), the points
   (ds:0xa264), length (ds:0x3335) and index (ds:0x3337). */
void w2d_buildArmyRoutePreviewBlocks(int16_t x, int16_t y, const uint8_t *directions, uint8_t *end,
                                     uint8_t *points, uint8_t *length, uint8_t *index)
{
    W2DArmyRoute route;
    W2DPoint from = { x, y };
    memset(&route, 0, sizeof(route));
    memcpy(route.points, points, sizeof(route.points));
    route.end.x = word16(end, 0);
    route.end.y = word16(end, 2);
    route.length = word16(length, 0);
    route.index = word16(index, 0);
    w2d_buildArmyRoutePreview(&route, from, directions);
    memcpy(points, route.points, sizeof(route.points));
    put_word16(end, 0, (uint16_t)route.end.x);
    put_word16(end, 2, (uint16_t)route.end.y);
    put_word16(length, 0, (uint16_t)route.length);
    put_word16(index, 0, (uint16_t)route.index);
}
