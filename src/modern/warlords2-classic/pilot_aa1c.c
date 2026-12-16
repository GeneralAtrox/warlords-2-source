#include "pilot_aa1.h"
#include "pilot_p.h"
#include "pilot_y.h"
#include "image_bridge.h"

/* 1.02 1555:117b (path_trace, generatePath): walks from the move's start to its destination, each step to the
   neighbour with the smallest cost in the weight grid, writing the direction of every step into the path (at most
   0xc6 steps). When no neighbour is better, or the path is full, the destination becomes the position reached.
   The heading each step is direction_between(DI, CX, to): the original passes the last neighbour tried in the
   previous step, and for the first step the registers of its caller (path-finder: DI = 1, CX = the cost doScan left),
   not the position, which is why entryDi and entryCx are arguments. A random map (ds:0xe0) only takes
   diagonal steps through water that is not class 1. directions is the 48 bytes at ds:0x212: eight preference
   offsets, then dx and dy for the eight directions. */
void w2c_generatePathBlock(uint8_t *move, uint8_t *path, const uint8_t *randomMap, const uint8_t *terrain,
                           const uint8_t *weights, const uint8_t *tiles, const uint8_t *classes,
                           const uint8_t *directions, int16_t entryDi, int16_t entryCx)
{
    int16_t x = aa1_rs(move, 0), y = aa1_rs(move, 2);
    int16_t di = entryDi, cx = entryCx;
    int16_t status = aa1_rs(move, 10), random = aa1_rs(randomMap, 0);
    int16_t weight = aa1_rs(weights, (uint16_t)(x * 0x138 + y * 2));
    int16_t best = weight < 0 ? (int16_t)-weight : weight;
    int16_t count = 0;
    for (;;) {
        int water = 0, city = 0;
        if (aa1_rs(move, 4) == x && aa1_rs(move, 6) == y)
            return;
        if (status == 1) {
            uint8_t here = terrain[(uint16_t)(x * 0x9c + y)];
            water = (here & 8) != 0;
            city = (here & 0x10) != 0;
        }
        int16_t bestX = -1, bestY = -1, bestDir = 0;
        int16_t heading = W2C_CALL(w2c_lordsDirection)(di, cx, aa1_rs(move, 4), aa1_rs(move, 6));
        for (int k = 0; k < 8; ++k) {
            int16_t dir = (int16_t)((int16_t)(heading + aa1_rs(directions, (uint32_t)(2 * k))) % 8);
            di = (int16_t)(x + aa1_rs(directions, (uint32_t)(0x10 + dir * 2)));
            cx = (int16_t)(y + aa1_rs(directions, (uint32_t)(0x20 + dir * 2)));
            /* The original tests a random map's diagonal water (1555:1261) before the map bounds (12b9), reading the
               terrain and tile bytes of an off-map neighbour within their 64K segments. Either test skips that
               neighbour and the reads have no effect, so the bounds come first here: off the map the C buffers
               end (a step west of x 0 read 0xff64 bytes into the 17472-byte terrain). */
            if (di < 0 || di >= 0x70 || cx < 0 || cx >= 0x9c)
                continue;
            if (random != 0 && (dir & 1)) {
                if (!(terrain[(uint16_t)(di * 0x9c + cx)] & 8))
                    continue;
                if ((int8_t)classes[tiles[(uint16_t)(cx * 0xe0 + di * 2)]] == 1)
                    continue;
            }
            uint16_t raw = aa1_rd(weights, (uint16_t)(di * 0x138 + cx * 2));
            if (raw == 0x7530 || raw == 0x7531)
                continue;
            if (!city) {
                uint8_t next = terrain[(uint16_t)(di * 0x9c + cx)];
                if (!(next & 0x10) && status == 1 && ((water && !(next & 8)) || (!water && (next & 8))))
                    continue;
            }
            int16_t value = (int16_t)raw, magnitude = value < 0 ? (int16_t)-value : value;
            if (magnitude < best || (random != 0 && bestX == -1 && magnitude == best)) {
                best = magnitude;
                bestX = di;
                bestY = cx;
                bestDir = dir;
            }
        }
        if (count < 0xc6 && bestX != -1) {
            x = bestX;
            y = bestY;
            path[(uint16_t)count] = (uint8_t)bestDir;
            ++count;
        } else {
            aa1_wr(move, 4, (uint16_t)x);
            aa1_wr(move, 6, (uint16_t)y);
        }
    }
}

/* The blocks and scalars the path-finder (1555:000a) reads and writes, as one image of the bridge, and the
   handles and lock cells of the original's memory manager. */
static void finderImage(W2cMovementImage *image, uint8_t **handle[3], uint8_t **lock[3], const W2cAa1Finder *g)
{
    handle[0] = g->gridHandle;
    handle[1] = g->terrainHandle;
    handle[2] = g->cacheHandle;
    lock[0] = g->grid;
    lock[1] = g->terrain;
    lock[2] = g->cache;
    image->weights = *g->gridHandle;
    image->terrain = *g->terrainHandle;
    image->cache = *g->cacheHandle;
    image->ready = g->ready;
    image->radius = g->radius;
    image->sea_penalty = g->seaPenalty;
    image->ai_distance = g->aiDistance;
    image->random_map = g->randomMap;
    image->flag1de = g->flag1de;
    image->marked = g->marked;
    image->move_costs = g->moveCosts;
    image->move_cost_words = 10;
    image->fill = g->fill;
    image->hidden_map = g->hiddenMap;
    image->seen = g->seen;
    image->side = g->side;
    image->side_types = g->sideTypes;
    image->human_override = g->humanOverride;
    image->tiles = g->tiles;
    image->classes = g->classes;
    image->city_count = g->cityCount;
    image->cities = g->cities;
    image->city_records = 10;
}

#define FINDER(...) W2cAa1Finder g = {__VA_ARGS__}

/* 1.02 1555:000a (pathfind, testMovement): finds a path for the move and returns 1 when there is one. A move whose
   target is off the map returns 0. The stored routes (cache) and the one-step shortcut are tried first unless the
   bonus word has the AI bit (0x10); then the weight grid is set up (08bf), the target is given weight -1 and the
   wave runs, pass 0 then pass 1, until a pass finds the start. A found path is traced, and kept in the cache
   (the full cache for distances of 15 or more). The grid's cities are put back at the end. The call to andTrackIt
   (1555:13e4) tests an uninitialised local of the original, never 13, and is left out. Runs the live
   w2c_testMovement. */
int16_t w2c_testMovementBlock(uint8_t *move, uint8_t *path, uint8_t *ready, uint8_t **gridHandle,
                              uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t **cache, uint8_t **grid,
                              uint8_t **terrain, uint8_t *radius, uint8_t *seaPenalty, uint8_t *aiDistance,
                              uint8_t *randomMap, uint8_t *startTable, uint8_t *dxTable, uint8_t *dyTable,
                              uint8_t *directions, uint8_t *moveCosts, uint8_t *hiddenMap, uint8_t *seen,
                              uint8_t *side, uint8_t *sideTypes, uint8_t *humanOverride, uint8_t *flag1de,
                              uint8_t *marked, uint8_t *tiles, uint8_t *classes, uint8_t *cityCount,
                              uint8_t *cities, uint8_t *fill, uint8_t *dx, uint8_t *dy, uint8_t *portDirs)
{
    W2cBridge *b = w2c_bridgeReset();
    uint8_t **handle[3], **lock[3];
    W2cMovementImage image = {0};
    W2cMove m;
    int16_t result;
    FINDER(ready, gridHandle, terrainHandle, cacheHandle, cache, grid, terrain, radius, seaPenalty, aiDistance,
           randomMap, startTable, dxTable, dyTable, directions, moveCosts, hiddenMap, seen, side, sideTypes,
           humanOverride, flag1de, marked, tiles, classes, cityCount, cities, fill, dx, dy, portDirs);
    finderImage(&image, handle, lock, &g);
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, path, W2C_PATH_LENGTH);
    w2c_bridgeMovementHost(b, &image, handle, lock);
    result = w2c_testMovement(&b->movement, &m);
    /* The original locks the cache and the weights when it looks in the cache: unless the AI bit is set, and
       only for a target on the map. The host hooks lock the weights and terrain once the grid is built. */
    if (!(m.bonus & 16) && m.to.x >= 0 && m.to.x < W2C_MAP_WIDTH && m.to.y >= 0 && m.to.y < W2C_MAP_HEIGHT) {
        *lock[2] = *handle[2];
        *lock[0] = *handle[0];
    }
    w2c_bridgeMovementOut(b, &image);
    w2c_bridgeMovementMoveOut(&m, move, path, W2C_PATH_LENGTH);
    return result;
}

/* 1.02 1555:1ab9 (scanThisArmyLoc): sets the AI scan distance (ds:0x3f70) and runs the path-finder from (x, y) to
   itself with the AI bit (0x10) added to the bonus; the move and its 200-byte path live on the stack. Runs the
   live w2c_scanThisArmyLoc. */
void w2c_scanThisArmyLocBlock(int16_t distance, int16_t x, int16_t y, int16_t status, int16_t bonus, uint8_t *ready,
                              uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle,
                              uint8_t **cache, uint8_t **grid, uint8_t **terrain, uint8_t *radius,
                              uint8_t *seaPenalty, uint8_t *aiDistance, uint8_t *randomMap, uint8_t *startTable,
                              uint8_t *dxTable, uint8_t *dyTable, uint8_t *directions, uint8_t *moveCosts,
                              uint8_t *hiddenMap, uint8_t *seen, uint8_t *side, uint8_t *sideTypes,
                              uint8_t *humanOverride, uint8_t *flag1de, uint8_t *marked, uint8_t *tiles,
                              uint8_t *classes, uint8_t *cityCount, uint8_t *cities, uint8_t *fill, uint8_t *dx,
                              uint8_t *dy, uint8_t *portDirs)
{
    W2cBridge *b = w2c_bridgeReset();
    uint8_t **handle[3], **lock[3];
    W2cMovementImage image = {0};
    W2cPoint at = {x, y};
    FINDER(ready, gridHandle, terrainHandle, cacheHandle, cache, grid, terrain, radius, seaPenalty, aiDistance,
           randomMap, startTable, dxTable, dyTable, directions, moveCosts, hiddenMap, seen, side, sideTypes,
           humanOverride, flag1de, marked, tiles, classes, cityCount, cities, fill, dx, dy, portDirs);
    finderImage(&image, handle, lock, &g);
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementHost(b, &image, handle, lock);
    w2c_scanThisArmyLoc(&b->movement, distance, at, status, bonus);
    w2c_bridgeMovementOut(b, &image);
}
