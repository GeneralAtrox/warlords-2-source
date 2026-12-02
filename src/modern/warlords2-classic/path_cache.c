#include "path_cache.h"

#include <math.h>
#include <string.h>

/* The DOS subtraction and the final narrowing both operate on a 16-bit word. */
static int32_t signed_word(uint16_t word)
{
    return word <= 32767U ? (int32_t)word : (int32_t)word - 65536L;
}

int16_t w2c_lordsDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    double dx = signed_word((uint16_t)((uint16_t)x1 - (uint16_t)x2));
    double dy = signed_word((uint16_t)((uint16_t)y1 - (uint16_t)y2));
    uint16_t length = (uint16_t)sqrt(dx * dx + dy * dy);
    return (int16_t)signed_word(length);
}

void w2c_clearStore(W2cPathCache *cache, unsigned slot)
{
    memset(&cache->slot[slot], 0, sizeof(cache->slot[slot]));
}

void w2c_clearStorePaths(W2cPathCache *cache, int movement_memory_ready)
{
    if (movement_memory_ready) {
        for (unsigned slot = W2C_CACHE_SLOTS; slot > 0; --slot)
            w2c_clearStore(cache, slot - 1);
    }
}

int w2c_lordsCurmv0(W2cPoint *point, uint8_t direction)
{
    static const int8_t dx[] = {0, 1, 1, 1, 0, -1, -1, -1, 0};
    static const int8_t dy[] = {-1, -1, 0, 1, 1, 1, 0, -1, 0};
    if (direction >= sizeof(dx))
        return 0;
    uint16_t x = (uint16_t)((int32_t)point->x + dx[direction]);
    uint16_t y = (uint16_t)((int32_t)point->y + dy[direction]);
    /* Classic compares equality at the upper map edges after 16-bit addition. */
    if (x > INT16_MAX || y > INT16_MAX || x == 112 || y == 156)
        return 0;
    point->x = (int16_t)x;
    point->y = (int16_t)y;
    return 1;
}

int w2c_onStorePath(const W2cPathCache *cache, W2cPoint from, unsigned slot)
{
    const W2cStoreEntry *entry = &cache->slot[slot];
    W2cPoint position = entry->from;
    for (int step = 0; step < W2C_PATH_LENGTH; ++step) {
        uint8_t direction = entry->path[step];
        if (direction == W2C_END_OF_PATH)
            break;
        if (position.x == from.x && position.y == from.y)
            return step;
        if (!w2c_lordsCurmv0(&position, direction))
            break;
    }
    return -1;
}

int w2c_checkThisStore(W2cPathCache *cache, W2cMove *move, unsigned slot)
{
    W2cStoreEntry *entry = &cache->slot[slot];
    if (entry->to.x != move->to.x || entry->to.y != move->to.y ||
        entry->status != move->status || entry->bonus != move->bonus)
        return 0;
    int step = w2c_onStorePath(cache, move->from, slot);
    if (step < 0)
        return 0;
    memcpy(move->path, entry->path + step, W2C_PATH_LENGTH - (size_t)step);
    entry->count = 2;
    return 1;
}

int w2c_checkStore(W2cPathCache *cache, W2cMove *move, int full)
{
    if (!full)
        return w2c_checkThisStore(cache, move, 0);
    for (unsigned slot = 1; slot < W2C_CACHE_SLOTS; ++slot)
        if (w2c_checkThisStore(cache, move, slot))
            return 1;
    return 0;
}

void w2c_setStorePath(W2cPathCache *cache, int16_t distance, const W2cMove *move,
                      int full, W2cMapDistance map_distance)
{
    if (!map_distance)
        map_distance = w2c_lordsDistance;
    int slot = 0;
    if (full) {
        int16_t shortest = 10000;
        int shortest_slot = -1;
        for (slot = 1; slot < W2C_CACHE_SLOTS; ++slot) {
            const W2cStoreEntry *entry = &cache->slot[slot];
            if (entry->count == 0)
                break;
            int16_t length = map_distance(entry->to.x, entry->to.y, entry->from.x, entry->from.y);
            if (length < shortest) {
                shortest = length;
                shortest_slot = slot;
            }
        }
        if (slot == W2C_CACHE_SLOTS) {
            if (shortest_slot < 0 || shortest >= distance)
                return;
            slot = shortest_slot;
        }
    }
    W2cStoreEntry *entry = &cache->slot[slot];
    memcpy(entry->path, move->path, W2C_PATH_LENGTH);
    entry->count = 2;
    entry->status = move->status;
    entry->bonus = move->bonus;
    entry->from = move->from;
    entry->to = move->to;
}
