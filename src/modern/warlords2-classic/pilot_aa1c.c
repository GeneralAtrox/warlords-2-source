#include "pilot_aa1.h"
#include "pilot_p.h"
#include "pilot_y.h"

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

/* 1.02 1555:000a (pathfind, testMovement): finds a path for the move and returns 1 when there is one. A move whose
   target is off the map returns 0. The stored routes (cache) and the one-step shortcut are tried first unless the
   bonus word has the AI bit (0x10); then the weight grid is set up (08bf), the target is given weight -1 and the
   wave runs, pass 0 then pass 1, until a pass finds the start. A found path is traced, and kept in the cache
   (the full cache for distances of 15 or more). The grid's cities are put back at the end. The call to andTrackIt
   (1555:13e4) tests an uninitialised local of the original, never 13, and is left out. */
int16_t w2c_aa1Pathfind(const W2cAa1Finder *g, uint8_t *move, uint8_t *path)
{
    int16_t result = 0, lastCost = 0;
    int16_t toX = aa1_rs(move, 4), toY = aa1_rs(move, 6), bonus = aa1_rs(move, 8);
    int16_t distance = w2c_mapDistance(toX, toY, aa1_rs(move, 0), aa1_rs(move, 2));
    if (toX < 0 || toY < 0 || toX >= 0x70 || toY >= 0x9c)
        return 0;
    if (aa1_rd(g->ready, 0) == 0)
        w2c_setMoveMemoryBlock(g->gridHandle, g->terrainHandle, g->cacheHandle, g->ready, g->cache);
    for (int i = 0; i < 200; ++i)
        path[i] = 0xff;
    if ((bonus & 0x10) == 0) {
        if (w2c_checkStoreBlock(move, path, 0, g->cacheHandle, g->cache, g->gridHandle, g->grid))
            return 1;
        if (distance >= 15 && w2c_checkStoreBlock(move, path, 1, g->cacheHandle, g->cache, g->gridHandle, g->grid))
            return 1;
        if (distance == 1 &&
            w2c_setShortDistBlock(move, path, g->tiles, g->classes, g->moveCosts))
            return 1;
    }
    *g->grid = *g->gridHandle;
    *g->terrain = *g->terrainHandle;
    w2c_setLegalBlock(move, g->hiddenMap, *g->terrain, *g->grid, g->seaPenalty, g->tiles, g->classes, g->seen,
                      g->side, g->sideTypes, g->humanOverride, g->flag1de, g->marked, g->cityCount, g->cities,
                      g->fill, g->dx, g->dy, g->portDirs);
    uint32_t target = (uint16_t)(toX * 0x138 + toY * 2);
    if (aa1_rd(*g->grid, target) != 0x7531 || ((*g->terrain)[(uint16_t)(toX * 0x9c + toY)] & 0x80)) {
        aa1_wr(*g->grid, target, 0xffff);
        for (int16_t pass = 0; result == 0 && pass < 2; ++pass)
            result = w2c_doScanBlock(move, pass, g->radius, g->seaPenalty, g->aiDistance, g->randomMap,
                                     g->startTable, g->dxTable, g->dyTable, *g->terrain, *g->grid, &lastCost);
        if (result == 1 && (bonus & 0x10) == 0) {
            w2c_generatePathBlock(move, path, g->randomMap, *g->terrain, *g->grid, g->tiles, g->classes,
                                  g->directions, 1, lastCost);
            w2c_setStorePathBlock(distance, move, path, distance >= 15, g->cacheHandle, g->cache);
        }
    }
    w2c_resetLegalBlock(move, 0, g->flag1de, g->marked, *g->terrain, g->tiles, g->classes, g->cityCount, g->cities,
                        g->side, g->fill, g->dx, g->dy, g->portDirs);
    return result;
}

#define FINDER(...) W2cAa1Finder g = {__VA_ARGS__}

int16_t w2c_testMovementBlock(uint8_t *move, uint8_t *path, uint8_t *ready, uint8_t **gridHandle,
                              uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t **cache, uint8_t **grid,
                              uint8_t **terrain, uint8_t *radius, uint8_t *seaPenalty, uint8_t *aiDistance,
                              uint8_t *randomMap, uint8_t *startTable, uint8_t *dxTable, uint8_t *dyTable,
                              uint8_t *directions, uint8_t *moveCosts, uint8_t *hiddenMap, uint8_t *seen,
                              uint8_t *side, uint8_t *sideTypes, uint8_t *humanOverride, uint8_t *flag1de,
                              uint8_t *marked, uint8_t *tiles, uint8_t *classes, uint8_t *cityCount,
                              uint8_t *cities, uint8_t *fill, uint8_t *dx, uint8_t *dy, uint8_t *portDirs)
{
    FINDER(ready, gridHandle, terrainHandle, cacheHandle, cache, grid, terrain, radius, seaPenalty, aiDistance,
           randomMap, startTable, dxTable, dyTable, directions, moveCosts, hiddenMap, seen, side, sideTypes,
           humanOverride, flag1de, marked, tiles, classes, cityCount, cities, fill, dx, dy, portDirs);
    return w2c_aa1Pathfind(&g, move, path);
}

/* 1.02 1555:1ab9 (scanThisArmyLoc): sets the AI scan distance (ds:0x3f70) and runs the path-finder from (x, y) to
   itself with the AI bit (0x10) added to the bonus; the move and its 200-byte path live on the stack. */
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
    uint8_t move[12], path[200];
    FINDER(ready, gridHandle, terrainHandle, cacheHandle, cache, grid, terrain, radius, seaPenalty, aiDistance,
           randomMap, startTable, dxTable, dyTable, directions, moveCosts, hiddenMap, seen, side, sideTypes,
           humanOverride, flag1de, marked, tiles, classes, cityCount, cities, fill, dx, dy, portDirs);
    aa1_wr(aiDistance, 0, (uint16_t)distance);
    aa1_wr(move, 0, (uint16_t)x);
    aa1_wr(move, 2, (uint16_t)y);
    aa1_wr(move, 4, (uint16_t)x);
    aa1_wr(move, 6, (uint16_t)y);
    aa1_wr(move, 8, (uint16_t)(bonus | 0x10));
    aa1_wr(move, 10, (uint16_t)status);
    w2c_aa1Pathfind(&g, move, path);
}
