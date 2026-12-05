#ifndef WARLORDS2_CLASSIC_PILOT_AA1_H
#define WARLORDS2_CLASSIC_PILOT_AA1_H
#include <stdint.h>

#include "block_hooks.h"

/* Round 6 block forms of the Classic 1.02 movement path-finder (segment 1555) and the picture helpers.
   Globals are pointers to blocks with the original byte layout (block_hooks.h, check_function.py). `move` is
   the 12-byte move record: from x,y at +0,+2; to x,y at +4,+6; bonus at +8; status at +0xa; the far pointer to
   the 200-byte path at +0xc is passed as its own `path` argument. */

static inline uint16_t aa1_rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static inline int16_t aa1_rs(const uint8_t *b, uint32_t at) { return (int16_t)aa1_rd(b, at); }
static inline void aa1_wr(uint8_t *b, uint32_t at, uint16_t v)
{
    b[at] = (uint8_t)v;
    b[at + 1] = (uint8_t)(v >> 8);
}

/* 1a8b:0ae4 direction_between, 2012:1199 lordsDistance behind 1a8b:0acc: run as the original in the checker. */
W2C_CALLEE(int16_t, w2c_lordsDirection, (int16_t x1, int16_t y1, int16_t x2, int16_t y2));

int16_t w2c_setShortDistBlock(uint8_t *move, uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                              const uint8_t *moveCosts);
int16_t w2c_doScanBlock(const uint8_t *move, int16_t pass, uint8_t *radius, const uint8_t *seaPenalty,
                        const uint8_t *aiDistance, const uint8_t *randomMap, const uint8_t *startTable,
                        const uint8_t *dxTable, const uint8_t *dyTable, const uint8_t *terrain, uint8_t *weights,
                        int16_t *lastCost);
void w2c_generatePathBlock(uint8_t *move, uint8_t *path, const uint8_t *randomMap, const uint8_t *terrain,
                           const uint8_t *weights, const uint8_t *tiles, const uint8_t *classes,
                           const uint8_t *directions, int16_t entryDi, int16_t entryCx);
void w2c_blendMaskedPlaneBlock(const uint8_t *source, uint16_t sourceStride, uint8_t *dest, uint16_t destStride,
                               uint16_t width, uint16_t height, const uint8_t *mask, uint16_t maskStride);

/* Everything the path-finder (1555:000a) reads and writes. Filled in by the two exported entries below. */
typedef struct {
    uint8_t *ready, **gridHandle, **terrainHandle, **cacheHandle, **cache, **grid, **terrain;
    uint8_t *radius, *seaPenalty, *aiDistance, *randomMap, *startTable, *dxTable, *dyTable, *directions;
    uint8_t *moveCosts, *hiddenMap, *seen, *side, *sideTypes, *humanOverride, *flag1de, *marked, *tiles, *classes;
    uint8_t *cityCount, *cities, *fill, *dx, *dy, *portDirs;
} W2cAa1Finder;
int16_t w2c_aa1Pathfind(const W2cAa1Finder *g, uint8_t *move, uint8_t *path);

int16_t w2c_testMovementBlock(uint8_t *move, uint8_t *path, uint8_t *ready, uint8_t **gridHandle,
                              uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t **cache, uint8_t **grid,
                              uint8_t **terrain, uint8_t *radius, uint8_t *seaPenalty, uint8_t *aiDistance,
                              uint8_t *randomMap, uint8_t *startTable, uint8_t *dxTable, uint8_t *dyTable,
                              uint8_t *directions, uint8_t *moveCosts, uint8_t *hiddenMap, uint8_t *seen,
                              uint8_t *side, uint8_t *sideTypes, uint8_t *humanOverride, uint8_t *flag1de,
                              uint8_t *marked, uint8_t *tiles, uint8_t *classes, uint8_t *cityCount,
                              uint8_t *cities, uint8_t *fill, uint8_t *dx, uint8_t *dy, uint8_t *portDirs);
void w2c_scanThisArmyLocBlock(int16_t distance, int16_t x, int16_t y, int16_t status, int16_t bonus, uint8_t *ready,
                              uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle,
                              uint8_t **cache, uint8_t **grid, uint8_t **terrain, uint8_t *radius,
                              uint8_t *seaPenalty, uint8_t *aiDistance, uint8_t *randomMap, uint8_t *startTable,
                              uint8_t *dxTable, uint8_t *dyTable, uint8_t *directions, uint8_t *moveCosts,
                              uint8_t *hiddenMap, uint8_t *seen, uint8_t *side, uint8_t *sideTypes,
                              uint8_t *humanOverride, uint8_t *flag1de, uint8_t *marked, uint8_t *tiles,
                              uint8_t *classes, uint8_t *cityCount, uint8_t *cities, uint8_t *fill, uint8_t *dx,
                              uint8_t *dy, uint8_t *portDirs);
#endif
