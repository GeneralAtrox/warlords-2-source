#include "random_map.h"
#include "block_hooks.h"
#include "pilot_f.h"
#include "pilot_far.h"
#include "pilot_s.h"
#include "pilot_u.h"
#include "pilot_w.h"
#include <string.h>

static void markRoad(uint8_t *flags, int at)
{
    flags[at] = (uint8_t)((flags[at] & 0xe0) | 1);
}

static int passable(const uint8_t *ws, int x, int y)
{
    return w2c_mapWorkspaceTileIs457((int16_t)x, (int16_t)y, &ws);
}

/* 5311:05b4. Classic tests the same orientation flag before both
   pairs of approaches at 06f3 and 071d. Only 26h sets that flag. */
void w2c_createRoads(W2cRandom *rng, uint8_t *ws, uint8_t *map, const uint8_t *cities,
                     uint8_t *flags, uint8_t *table)
{
    int16_t n = 0;
    for (int16_t y = 1; y < 154; ++y) {
        for (int16_t x = 1; x < 110; ++x) {
            int cell = 2 * (y * RM_WIDTH + x);
            if (map[cell] != 0x26 || (map[cell + 2] != 0x28 && map[cell + 2] != 0x18)) continue;
            if (((passable(ws, x - 1, y) && passable(ws, x + 2, y)) ||
                 (passable(ws, x, y - 1) && passable(ws, x, y + 2))) && n < 50) {
                w2c_bridgePut(table, 2u * n, x);
                w2c_bridgePut(table, 100 + 2u * n, y);
                w2c_bridgePut(table, 200 + 2u * n, 1);
                ++n;
            }
        }
    }
    while (n) {
        int16_t i = w2c_pickSpacedCityCandidate(rng, table, n, cities,
                                               cities + 2);
        if (i < 0) break;
        w2c_bridgePut(table, 300 + 2u * i, 1);
        int at = w2c_bridgeWord(table, 100 + 2u * i) * RM_WIDTH + w2c_bridgeWord(table, 2u * i);
        map[2 * at] = 0x85;
        map[2 * at + 2] = 0x86;
        ws[RM_TILES + at] = ws[RM_TILES + at + 1] = 1;
        markRoad(flags, at + 2);
        markRoad(flags, at - 1);
    }
}

/* 5311:01f6 scans the six coastal pictures and tests three cells
   seaward. The six signed strides follow the jump table at 03b7. */
void w2c_placeRandomRuinsAndTemples(W2cRandom *rng, uint8_t *ws, uint8_t *map, const uint8_t *cities,
                                    uint8_t *table)
{
    static const int stride[6] = {-1, -RM_WIDTH, 1, -1, RM_WIDTH, 1};
    for (int16_t y = 1; y < 154; ++y) {
        for (int16_t x = 1; x < 110; ++x) {
            if (w2c_dice(rng, 1, 2, -1)) continue;
            int at = y * RM_WIDTH + x;
            int k = map[2 * at] - 0x20;
            if ((unsigned)k >= 6) continue;
            const uint8_t *tile = ws + RM_TILES + at;
            int d = stride[k];
            if (tile[d] != RM_WATER || tile[2*d] != RM_WATER || tile[3*d] != RM_WATER) continue;
            if (w2c_nearestListedPointDistance(table, x, y) <= 14) continue;
            for (unsigned slot = 0; slot < 100; slot += 2) {
                if (w2c_bridgeWord(table, slot) != -1) continue;
                w2c_bridgePut(table, slot, x);
                w2c_bridgePut(table, slot + 100, y);
                break;
            }
        }
    }
    w2c_bridgePut(table, 400, -1);
    for (int selected = 0;; ++selected) {
        int i = w2c_pickFarthestSiteIndex(rng, table, cities);
        if (i < 0 || selected >= 10) break;
        unsigned offset = 2u * i;
        w2c_bridgePut(table, offset + 300, 1);
        int at = w2c_bridgeWord(table, offset) + RM_WIDTH * w2c_bridgeWord(table, offset + 100);
        map[at * 2 + 1] |= 0x80;
    }
}

void w2c_initSiteCandidateTable(W2cRandom *rng, uint8_t *ws, uint8_t *map, const uint8_t *cities,
                                uint8_t *flags, uint8_t *table)
{
    memset(table, 255, 600);
    memset(table + 300, 0, 100);
    w2c_createRoads(rng, ws, map, cities, flags, table);
    for (unsigned slot = 0; slot < 50; ++slot) {
        unsigned i = 2 * slot;
        if (w2c_bridgeWord(table, i + 300)) continue;
        for (unsigned field = 0; field < 6; ++field)
            if (field != 3) w2c_bridgePut(table, field * 100 + i, -1);
    }
    w2c_placeRandomRuinsAndTemples(rng, ws, map, cities, table);
}

/* The DOS road entry receives the table and two points. The pathfinder
   uses the current world's movement grid for the duration of the loop. */
W2C_CALLEE_HOOK(int16_t, w2c_runRoad,
                (uint8_t *table, int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t stop))
static W2cRandomWorld *roadWorld;
static W2cMovement *roadMovement;

int16_t w2c_runRoad(uint8_t *table, int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t stop)
{
    W2cRandomWorld *w = roadWorld;
    W2cMovement *system = roadMovement;
    W2cPoint a = {x, y}, b = {tx, ty};
    W2cMove move = {0};
    move.from = a;
    move.to = b;
    move.status = 1;
    if (!w || !system || !w2c_testMovement(system, &move)) return 0;
    for (int i = 0; i < W2C_PATH_LENGTH && !rmSame(a, b); ++i) {
        if (move.path[i] == 255 || !w2c_lordsCurmv0(&a, move.path[i])) break;
        int cell = a.y * RM_WIDTH + a.x;
        if ((unsigned)cell >= RM_CELLS || (stop && (w->flags[cell] & 31))) break;
        uint8_t tile = *rmCell(w->workspace, a);
        if (tile >= 1 && tile <= RM_SHORE) {
            uint8_t kind = w->scenario[RM_CLASSES + w->map[2 * cell]];
            if (kind < 1 || kind > RM_SHORE) {
                /* 5311:0c1c centres the display, then sets and draws the marker. */
                w2c_bridgePutPoint(w->scenario, 0x17d, a);
                if (w->host.road_marker) w->host.road_marker(w->host.user, a.x, a.y, 1, 15);
            }
        } else {
            markRoad(w->flags, cell);
            w2c_drawMiniMapCell(a.x, a.y, w->preview, w->flags, w->workspace);
        }
        if (i % 6 == 5) w2c_markNearbyLocations(table, a.x, a.y, w->scenario);
    }
    return 1;
}

int16_t w2c_connectTwoCitiesWithRoad(W2cRandom *rng, uint8_t *table, int16_t first, int16_t second,
                                     const uint8_t *cities, const uint8_t *ws, const uint8_t *offsets)
{
    W2cPoint ends[2];
    for (int i = 0; i < 2; ++i) {
        W2cPoint city = w2c_bridgePoint(cities, 65u * (i ? second : first));
        int16_t pos[2];
        if (!w2c_randomNearbyTileIs457(rng, city.x, city.y, pos, offsets, ws)) return 0;
        ends[i].x = pos[0];
        ends[i].y = pos[1];
    }
    if (rmSame(ends[0], ends[1])) return 0;
    return W2C_CALL(w2c_runRoad)(table, ends[0].x, ends[0].y, ends[1].x, ends[1].y, 0);
}

void w2c_setupRandomRuinsSitesAndRoads(W2cRandomWorld *w)
{
    static const int16_t offsets[24] = {-1,-1, 0,-1, 1,-1, 2,-1, 2,0, 2,1, 2,2, 1,2, 0,2, -1,2, -1,1, -1,0};
    static const int16_t costs[12] = {1,1,3,3,4,5,7,2,5,2,1,7};
    uint8_t table[700], first[2], second[2];
    w2c_updateRandomMapProgress(81);
    w2c_smoothRandomMapTerrain(w->pass.rng, w->workspace, w->preview, w->flags, w->map, w->scenario + RM_SITES);
    for (int i = 0; i < RM_CELLS; ++i) {
        w->map[2 * i + 1] &= 0x7f;
        w->flags[i] &= 0xe0;
    }
    w2c_updateRandomMapProgress(82);
    w2c_initSiteCandidateTable(w->pass.rng, w->workspace, w->map, w->scenario + RM_COUNT, w->flags, table);
    memset(table + 600, 0, 100);
    w2c_updateRandomMapProgress(83);
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesIn(b, w->scenario + RM_COUNT);
    memcpy(b->tiles, w->map, sizeof(b->tiles));
    memcpy(b->classes, w->scenario + RM_CLASSES, sizeof(b->classes));
    b->rules.random_move_cost = costs;
    b->rules.visibility = w->flags;
    b->movement.map.move_cost = costs;
    roadWorld = w;
    roadMovement = &b->movement;
    int16_t shown = 84;
    while (w2c_pickDistantSitePair(w->pass.rng, table, first, second, w->scenario + RM_COUNT)) {
        if (shown < 90 && !w2c_dice(w->pass.rng, 1, 3, -1)) w2c_updateRandomMapProgress(shown++);
        w2c_setTerrain(&b->movement, 14, 1);
        w2c_connectTwoCitiesWithRoad(w->pass.rng, table, first[0], second[0], w->scenario + RM_CITIES,
                                     w->workspace, (const uint8_t *)offsets);
    }
    roadMovement = NULL;
    roadWorld = NULL;
    for (int i = 0; i < RM_CELLS; ++i)
        if (w->workspace[RM_TILES + i] == 11) w->flags[i] &= 0xe0;
}


#ifdef W2C_COMPARE
/* With planar drawing disabled, the marker leaves these five DOS words. */
static void captureRoadMarker(void *user, int16_t x, int16_t y, int16_t kind, int16_t colour)
{
    uint8_t *p = user;
    w2c_bridgePut(p, 0, kind);
    w2c_bridgePut(p, 2, (int16_t)((w2c_bridgeWord(p, 2) + 1) & 3));
    w2c_bridgePut(p, 4, colour);
    w2c_bridgePut(p, 6, x);
    w2c_bridgePut(p, 8, y);
}

/* Bind the pathfinder's DOS handle cells and the raw map to the same road
   loop as the game. Its movement cache persists between calls in the game. */
int16_t w2c_runRoadBlocks(uint8_t *table, int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t stop,
                           uint8_t *ws, uint8_t *scenario, uint8_t *tiles, uint8_t *seen,
                           uint8_t *ready, uint8_t **grid, uint8_t **terrain, uint8_t **cache,
                           uint8_t **gridLock, uint8_t **terrainLock, uint8_t **cacheLock,
                           uint8_t *radius, uint8_t *sea, uint8_t *ai, uint8_t *random,
                           uint8_t *flag, uint8_t *marked, uint8_t *costs, uint8_t *fill, uint8_t *human, uint8_t *marker)
{
    static W2cRandomWorld world;
    W2cBridge *b = w2c_bridgeReset();
    uint8_t **handles[3] = {grid, terrain, cache};
    uint8_t **locks[3] = {gridLock, terrainLock, cacheLock};
    W2cMovementImage image = {0};
    image.weights = *grid;
    image.terrain = *terrain;
    image.cache = *cache;
    image.ready = ready;
    image.radius = radius;
    image.sea_penalty = sea;
    image.ai_distance = ai;
    image.random_map = random;
    image.flag1de = flag;
    image.marked = marked;
    image.move_costs = costs;
    image.move_cost_words = 10;
    image.fill = fill;
    image.hidden_map = scenario + 0x124;
    image.seen = seen;
    image.side = scenario + 0x110;
    image.side_types = scenario + 0xd0;
    image.human_override = human;
    image.tiles = tiles;
    image.classes = scenario + RM_CLASSES;
    image.city_count = scenario + RM_COUNT;
    image.cities = scenario + RM_CITIES;
    image.city_records = 2;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementHost(b, &image, handles, locks);
    memcpy(world.workspace, ws, RM_BYTES);
    memcpy(world.map, tiles, sizeof(world.map));
    memcpy(world.scenario, scenario, sizeof(world.scenario));
    memcpy(world.flags, seen, sizeof(world.flags));
    world.host.user = marker;
    world.host.road_marker = captureRoadMarker;
    roadWorld = &world;
    roadMovement = &b->movement;
    int16_t result = w2c_runRoad(table, x, y, tx, ty, stop);
    roadMovement = NULL;
    roadWorld = NULL;
    if ((unsigned)tx < RM_WIDTH && (unsigned)ty < RM_HEIGHT) {
        *cacheLock = *cache;
        *gridLock = *grid;
    }
    w2c_bridgeMovementOut(b, &image);
    memcpy(seen, world.flags, sizeof(world.flags));
    memcpy(scenario, world.scenario, sizeof(world.scenario));
    return result;
}
#endif
