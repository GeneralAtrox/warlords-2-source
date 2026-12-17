#include "path_cache.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); return 1; } } while (0)

static int16_t horizontal_distance(int16_t to_x, int16_t to_y, int16_t from_x, int16_t from_y)
{
    (void)to_y;
    (void)from_y;
    return (int16_t)(to_x - from_x);
}

typedef char StoreEntryMustBe214Bytes[sizeof(W2cStoreEntry) == 214 ? 1 : -1];

int main(void)
{
    static W2cPathCache cache;
    W2cMove move = {{4, 8}, {7, 8}, 17, 23, {2, 2, 2, W2C_END_OF_PATH}};
    W2cPoint corner = {111, 155};
    CHECK(!w2c_lordsCurmv0(&corner, 3));
    CHECK(corner.x == 111 && corner.y == 155);
    CHECK(w2c_lordsCurmv0(&corner, 7));
    CHECK(corner.x == 110 && corner.y == 154);

    memset(cache.slot, 0x3b, sizeof(cache.slot));
    w2c_clearStorePaths(&cache, 0);
    CHECK(cache.slot[9].path[199] == 0x3b);
    w2c_clearStore(&cache, 9);
    CHECK(cache.slot[9].path[199] == 0 && cache.slot[10].path[0] == 0x3b);
    w2c_clearStorePaths(&cache, 1);
    w2c_setStorePath(&cache, 3, &move, 1, horizontal_distance);
    CHECK(cache.slot[0].count == 0 && cache.slot[1].count == 2);
    CHECK(cache.slot[1].status == 23 && cache.slot[1].bonus == 17);
    CHECK(w2c_onStorePath(&cache, move.to, 1) == -1);
    move.from.x = 5;
    memset(move.path, 0xeb, sizeof(move.path));
    CHECK(!w2c_checkStore(&cache, &move, 0));
    CHECK(w2c_checkStore(&cache, &move, 1));
    CHECK(move.path[0] == 2 && move.path[1] == 2 && move.path[2] == W2C_END_OF_PATH);
    CHECK(move.path[198] == 0 && move.path[199] == 0xeb);
    move.bonus = 18;
    CHECK(!w2c_checkThisStore(&cache, &move, 1));
    for (unsigned slot = 1; slot < W2C_CACHE_SLOTS; ++slot)
        cache.slot[slot] = cache.slot[1];
    w2c_setStorePath(&cache, 3, &move, 1, horizontal_distance);
    CHECK(cache.slot[1].bonus == 17);
    w2c_setStorePath(&cache, 4, &move, 1, horizontal_distance);
    CHECK(cache.slot[1].bonus == 18 && cache.slot[2].bonus == 17);
    return 0;
}
