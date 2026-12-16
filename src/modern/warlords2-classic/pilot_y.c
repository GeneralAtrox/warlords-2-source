#include "pilot_y.h"
#include "path_cache.h"
#include "pilot_a.h"
#include "pilot_p.h"
#include "image_bridge.h"

/* 1.02 1555:146c (clearStore): zeroes cache slot `slot` (214 bytes: 7 header words, then the 200 path bytes). Locks the cache handle at
   ds:0x3f7e into the far pointer ds:0x3f72. Runs the live w2c_clearStore. */
void w2c_clearStoreBlock(int16_t slot, uint8_t **cacheHandle, uint8_t **cache)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    *cache = *cacheHandle;
    image.cache = *cache;
    w2c_bridgeMovementIn(b, &image);
    w2c_clearStore(&b->cache, (unsigned)slot);
    w2c_bridgeMovementOut(b, &image);
}

/* 1.02 1555:0350 (clearStorePaths): when ds:0xde (movement memory ready) is set, clears slots 19 down to 0. Runs the live
   w2c_clearStorePaths. */
void w2c_clearStorePathsBlock(const uint8_t *ready, uint8_t **cacheHandle, uint8_t **cache)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    int16_t on = w2c_bridgeWord(ready, 0);
    if (on != 0)
        *cache = *cacheHandle;
    image.cache = *cacheHandle;
    w2c_bridgeMovementIn(b, &image);
    w2c_clearStorePaths(&b->cache, on);
    w2c_bridgeMovementOut(b, &image);
}

/* 1.02 1555:02f2 (path_init): allocates the three movement blocks (0x8880 weights at ds:0x3f86, 0x4440 terrain at
   ds:0x3f82, 0x10b8 cache at ds:0x3f7e), sets ds:0xde and clears the cache. Runs the live w2c_setMoveMemory; the
   host hook of the bridge makes its three requests w2c_blockAlloc blocks. */
void w2c_setMoveMemoryBlock(uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t *ready,
                            uint8_t **cache)
{
    W2cBridge *b = w2c_bridgeReset();
    uint8_t **handle[3] = {gridHandle, terrainHandle, cacheHandle};
    uint8_t **lock[3] = {NULL, NULL, cache};
    W2cMovementImage image = {0};
    image.ready = ready;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementHost(b, &image, handle, lock);
    w2c_setMoveMemory(&b->movement);
    w2c_bridgeMovementOut(b, &image);
}

/* 1.02 1555:165c (onStorePath): walks cache slot `slot`'s path from its start (words +6,+8), returns the step at
   which the walk stands on (x, y), or -1 when the path ends (0xff), a step is refused, or 200 steps pass. Runs the
   live w2c_onStorePath. */
int16_t w2c_onStorePathBlock(int16_t x, int16_t y, int16_t slot, const uint8_t *cache)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cPoint at = {x, y};
    image.cache = (uint8_t *)cache;
    w2c_bridgeMovementIn(b, &image);
    return (int16_t)w2c_onStorePath(&b->cache, at, (unsigned)slot);
}

/* 1.02 1555:1595 (checkThisStore): 1 when slot `slot` holds the same destination, mode words (move +8, +0xa) as
   the move and its path passes through the move's start; the rest of the path then is copied to the move's path
   buffer and the slot's count becomes 2. Runs the live w2c_checkThisStore. */
int16_t w2c_checkThisStoreBlock(const uint8_t *move, uint8_t *path, int16_t slot, uint8_t *cache)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    int16_t result;
    image.cache = cache;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, path, W2C_PATH_LENGTH);
    result = (int16_t)w2c_checkThisStore(&b->cache, &m, (unsigned)slot);
    w2c_bridgeMovementOut(b, &image);
    w2c_bridgeMovementMoveOut(&m, NULL, path, W2C_PATH_LENGTH);
    return result;
}

/* 1.02 1555:1508 (checkStore): locks the cache (ds:0x3f7e to 0x3f72) and the weights (ds:0x3f86 to 0x3f7a), then
   asks checkThisStore for slot 0 (`full` zero) or slots 1..19 until one matches. Runs the live w2c_checkStore. */
int16_t w2c_checkStoreBlock(const uint8_t *move, uint8_t *path, int16_t full, uint8_t **cacheHandle,
                            uint8_t **cache, uint8_t **gridHandle, uint8_t **grid)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    int16_t result;
    *cache = *cacheHandle;
    *grid = *gridHandle;
    image.cache = *cache;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, path, W2C_PATH_LENGTH);
    result = (int16_t)w2c_checkStore(&b->cache, &m, full);
    w2c_bridgeMovementOut(b, &image);
    w2c_bridgeMovementMoveOut(&m, NULL, path, W2C_PATH_LENGTH);
    return result;
}

/* 1.02 1555:16f0 (setStorePath): stores the move's path in cache slot 0 (`full` zero), or in the first empty slot
   of 1..19, or in the slot of the shortest stored route when that is shorter than `distance`. The 200 path bytes
   are copied. The stored length is mapDistance(to, from). Runs the live w2c_setStorePath. */
void w2c_setStorePathBlock(int16_t distance, const uint8_t *move, const uint8_t *path, int16_t full,
                           uint8_t **cacheHandle, uint8_t **cache)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    *cache = *cacheHandle;
    image.cache = *cache;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, path, W2C_PATH_LENGTH);
    w2c_setStorePath(&b->cache, distance, &m, full, NULL);
    w2c_bridgeMovementOut(b, &image);
}
