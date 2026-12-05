#include "pilot_y.h"
#include "path_cache.h"
#include "pilot_a.h"
#include "pilot_p.h"

#define SLOT 0xd6u

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 1555:146c (clearStore): zeroes cache slot `slot` (214 bytes: 7 header words, then the 200 path bytes). Locks the cache handle at
   ds:0x3f7e into the far pointer ds:0x3f72. */
void w2c_clearStoreBlock(int16_t slot, uint8_t **cacheHandle, uint8_t **cache)
{
    *cache = *cacheHandle;
    uint32_t base = (uint32_t)(uint16_t)(slot * (int16_t)SLOT);
    for (int cx = 0xc7; cx >= 0; --cx)
        (*cache)[(uint16_t)(base + cx + 0xe)] = 0;
    for (uint32_t off = 0; off <= 0xc; off += 2)
        wr(*cache, (uint16_t)(base + off), 0);
}

/* 1.02 1555:0350 (clearStorePaths): when ds:0xde (movement memory ready) is set, clears slots 19 down to 0. */
void w2c_clearStorePathsBlock(const uint8_t *ready, uint8_t **cacheHandle, uint8_t **cache)
{
    if (rd(ready, 0) == 0)
        return;
    for (int si = 0x14; si-- > 0;)
        w2c_clearStoreBlock((int16_t)si, cacheHandle, cache);
}

/* 1.02 1555:02f2 (path_init): allocates the three movement blocks (0x8880 weights at ds:0x3f86, 0x4440 terrain at
   ds:0x3f82, 0x10b8 cache at ds:0x3f7e), sets ds:0xde and clears the cache. */
void w2c_setMoveMemoryBlock(uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t *ready,
                            uint8_t **cache)
{
    *gridHandle = w2c_blockAlloc(0x8880);
    *terrainHandle = w2c_blockAlloc(0x4440);
    *cacheHandle = w2c_blockAlloc(0x10b8);
    wr(ready, 0, 1);
    w2c_clearStorePathsBlock(ready, cacheHandle, cache);
}

/* 1.02 1555:165c (onStorePath): walks cache slot `slot`'s path from its start (words +6,+8), returns the step at
   which the walk stands on (x, y), or -1 when the path ends (0xff), a step is refused, or 200 steps pass. */
int16_t w2c_onStorePathBlock(int16_t x, int16_t y, int16_t slot, const uint8_t *cache)
{
    const uint8_t *entry = cache + (uint16_t)(slot * (int16_t)SLOT);
    W2cPoint pos = {(int16_t)rd(entry, 6), (int16_t)rd(entry, 8)};
    for (int si = 0; si < 0xc8; ++si) {
        uint8_t dir = entry[0xe + si];
        if (dir == 0xff)
            return -1;
        if (pos.x == x && pos.y == y)
            return (int16_t)si;
        if (!w2c_lordsCurmv0(&pos, dir))
            return -1;
    }
    return -1;
}

/* 1.02 1555:1595 (checkThisStore): 1 when slot `slot` holds the same destination, mode words (move +8, +0xa) as
   the move and its path passes through the move's start; the rest of the path then is copied to the move's path
   buffer and the slot's count becomes 2. */
int16_t w2c_checkThisStoreBlock(const uint8_t *move, uint8_t *path, int16_t slot, uint8_t *cache)
{
    uint8_t *entry = cache + (uint16_t)(slot * (int16_t)SLOT);
    if (rd(move, 4) != rd(entry, 0xa) || rd(move, 6) != rd(entry, 0xc) || rd(move, 0xa) != rd(entry, 2) ||
        rd(move, 8) != rd(entry, 4))
        return 0;
    int16_t step = w2c_onStorePathBlock((int16_t)rd(move, 0), (int16_t)rd(move, 2), slot, cache);
    if (step == -1)
        return 0;
    for (int cx = step, di = 0; cx < 0xc8; ++cx, ++di)
        path[di] = entry[0xe + cx];
    wr(entry, 0, 2);
    return 1;
}

/* 1.02 1555:1508 (checkStore): locks the cache (ds:0x3f7e to 0x3f72) and the weights (ds:0x3f86 to 0x3f7a), then
   asks checkThisStore for slot 0 (`full` zero) or slots 1..19 until one matches. */
int16_t w2c_checkStoreBlock(const uint8_t *move, uint8_t *path, int16_t full, uint8_t **cacheHandle,
                            uint8_t **cache, uint8_t **gridHandle, uint8_t **grid)
{
    int16_t found = 0;
    *cache = *cacheHandle;
    *grid = *gridHandle;
    if (full != 0) {
        for (int16_t si = 1; si < 0x14; ++si)
            if (w2c_checkThisStoreBlock(move, path, si, *cache)) {
                found = 1;
                break;
            }
    } else if (w2c_checkThisStoreBlock(move, path, 0, *cache)) {
        found = 1;
    }
    return found;
}

/* 1.02 1555:16f0 (setStorePath): stores the move's path in cache slot 0 (`full` zero), or in the first empty slot
   of 1..19, or in the slot of the shortest stored route when that is shorter than `distance`. The 200 path bytes
   are copied. The stored length is mapDistance(to, from). */
void w2c_setStorePathBlock(int16_t distance, const uint8_t *move, const uint8_t *path, int16_t full,
                           uint8_t **cacheHandle, uint8_t **cache)
{
    int16_t slot = -1, shortest = 10000, shortestSlot = -1;
    int store = 1;
    *cache = *cacheHandle;
    if (full != 0) {
        for (int16_t si = 1; si < 0x14; ++si) {
            const uint8_t *e = *cache + si * SLOT;
            if (rd(e, 0) == 0) {
                slot = si;
                break;
            }
            int16_t d = w2c_mapDistance((int16_t)rd(e, 0xa), (int16_t)rd(e, 0xc), (int16_t)rd(e, 6),
                                        (int16_t)rd(e, 8));
            if (d < shortest) {
                shortest = d;
                shortestSlot = si;
            }
        }
        if (slot == -1 && shortestSlot == -1)
            store = 0;
        if (slot == -1 && shortest < distance)
            slot = shortestSlot;
        if (slot == -1)
            store = 0;
    } else {
        slot = 0;
    }
    if (!store)
        return;
    uint8_t *e = *cache + (uint16_t)(slot * (int16_t)SLOT);
    for (int si = 0xc7; si >= 0; --si)
        e[0xe + si] = path[si];
    wr(e, 0, 2);
    wr(e, 2, rd(move, 0xa));
    wr(e, 4, rd(move, 8));
    wr(e, 6, rd(move, 0));
    wr(e, 8, rd(move, 2));
    wr(e, 0xa, rd(move, 4));
    wr(e, 0xc, rd(move, 6));
}
