#include "pilot_dm.h"

#include <string.h>

#include "movement.h"

enum { ROUTES = W2D_MAP_WIDTH * W2D_MAP_HEIGHT, MOVE_HEAD = 12 };

static int16_t word16(const uint8_t *block)
{
    return (int16_t)(block[0] | block[1] << 8);
}

static const uint8_t *tile(const uint8_t *frame, int16_t x, int16_t y)
{
    return frame + (int32_t)x * W2D_MAP_HEIGHT + y;
}

/* 2.2.6 9901:259c (FUN_9901_259c): locks the pathfinder handle (ds:0x2166) and reads the tile byte at
   x * 156 + y of the frame through the cached frame pointer (ds:0x8df8). */
int16_t w2d_terrainInfoBlocks(const uint8_t *frame, int16_t x, int16_t y, int16_t *sea, int16_t *land)
{
    return w2d_terrainInfo(*tile(frame, x, y), sea, land);
}

/* 2.2.6 9901:24a6 (FUN_9901_24a6): the cost of the tile at (x, y) for the move. The original takes a far
   pointer to the move record, whose first 12 bytes are W2DMove's from, to, bonus and status. */
uint8_t w2d_terrainCostBlocks(const uint8_t *frame, const uint8_t *move, int16_t x, int16_t y, int16_t bonus,
                              int16_t *stop)
{
    W2DMove head;
    memset(&head, 0, sizeof head);
    memcpy(&head, move, MOVE_HEAD);
    return (uint8_t)w2d_terrainCost(&head, *tile(frame, x, y), bonus, stop);
}

/* 2.2.6 9901:1eb4 (FUN_9901_1eb4): zeroes route slot `slot` of the frame's cache. */
void w2d_clearStoreBlocks(uint8_t *frame, int16_t slot)
{
    w2d_clearStore((W2DRouteCache *)(frame + ROUTES), (unsigned)slot);
}

/* 2.2.6 9901:0469 (FUN_9901_0469): all 20 slots when the movement memory is ready (word ds:0x2168). */
void w2d_clearStorePathsBlocks(uint8_t *frame, const uint8_t *ready)
{
    w2d_clearStorePaths((W2DRouteCache *)(frame + ROUTES), word16(ready));
}

/* 2.2.6 9901:20c8 (FUN_9901_20c8): the step of route slot `slot` that stands on (x, y), or -1. */
int16_t w2d_onStorePathBlocks(const uint8_t *frame, int16_t x, int16_t y, int16_t slot)
{
    W2DPoint from = { x, y };
    return w2d_onStorePath((const W2DRouteCache *)(frame + ROUTES), from, (unsigned)slot);
}
