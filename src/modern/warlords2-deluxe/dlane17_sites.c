/* W2.EXE 2.2.4. Workspace coordinates index a 112 x 156 byte plane.
   City records are packed, with a 65-byte stride. */
#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"
#include "deluxe.h"

void w2d_rmClearTerrain(uint8_t *ws, uint8_t *flags)
{
    for (int x = 0; x < RM_WIDTH; ++x) {
        for (int y = 0; y < RM_HEIGHT; ++y) {
            *rmTile(ws, x, y) = RM_WATER;
            flags[y * RM_WIDTH + x] &= 0xe0;
        }
    }
}

void w2d_rmRandomSideNames(uint32_t *seed, const uint8_t *ws, uint8_t *names)
{
    for (int i = 0; i < 8; ++i) {
        int pick = w2d_scenarioDice(seed, 1, 5, -1);
        const uint8_t *name = ws + 0x764 + i * 100 + pick * 20;
        memcpy(names + 20 * i, name, strlen((const char *)name) + 1);
    }
}

void w2d_rmRandomGold(uint32_t *seed, uint8_t *accounts)
{
    for (int i = 0; i < 8; ++i)
        rmPutWord(accounts + i * 20, w2d_scenarioDice(seed, 3, 50, 20));
}

void w2d_rmReadCityTiles(uint32_t *seed, const uint8_t *tiles, uint8_t *table)
{
    int n = 0;
    for (int y = 0; y < RM_HEIGHT; ++y) {
        for (int x = 0; x < RM_WIDTH; ++x) {
            if (tiles[2 * (y * RM_WIDTH + x)] != 0x60)
                continue;
            uint8_t *city = table + 2 + n * 65;
            rmPutWord(city, x);
            rmPutWord(city + 2, y);
            city[21] = 15;
            city[20] = (uint8_t)w2d_scenarioDice(seed, 1, 3, 2);
            ++n;
        }
    }
    rmPutWord(table, n);
}

int16_t w2d_rmFindCityInArea(int16_t area, uint32_t *seed, const uint8_t *table)
{
    int left = area % 4 * 28, top = area / 4 * 78;
    int16_t pick = 0;
    for (int attempt = 0; attempt < 202; ++attempt) {
        pick = w2d_scenarioDice(seed, 1, rmWord(table), -1);
        const uint8_t *city = table + 2 + pick * 65;
        int x = rmWord(city), y = rmWord(city + 2);
        if (x >= left && x < left + 28 && y >= top && y < top + 78)
            break;
    }
    return pick;
}

/* Deluxe uses byte flags and the scenario RNG, unlike the Classic word flags. */
int16_t w2d_rmRandomCityValue(int16_t index, uint32_t *seed, const uint8_t *cities, const uint8_t *flags)
{
    if (cities[index * 65 + 21] != 15) return 9;
    int16_t value = w2d_scenarioDice(seed, 1, 4, -1);
    if (flags[0]) value += 4;
    if (flags[2]) value += 2;
    if (flags[1]) --value;
    if (flags[4]) value -= 2;
    if (value >= 9) return 9;
    return value <= 0 ? 0 : value;
}

int16_t w2d_rmPickRoadStart(int16_t x, int16_t y, int16_t *point, uint32_t *seed,
                            const int16_t *offsets)
{
    for (int i = 0; i < 8; ++i) {
        int j = w2d_scenarioDice(seed, 1, 12, -1) * 2;
        point[0] = (int16_t)(x + offsets[j]);
        point[1] = (int16_t)(y + offsets[j + 1]);
        if (W2D_CALL(w2d_l17_roadTerrain)(point[0], point[1])) return 1;
    }
    return 0;
}

int16_t w2d_rmPickRoadPair(uint8_t *work, int16_t *from, int16_t *to, uint32_t *seed,
                           const int16_t *count, const uint8_t *cities)
{
    for (;;) {
        int16_t first = -1;
        for (int i = 0; i < 80; ++i) {
            int16_t pick = w2d_scenarioDice(seed, 1, *count, -1);
            if (!work[600 + pick]) {
                first = pick;
                break;
            }
        }
        if (first == -1) return 0;
        work[600 + first] = 1;
        const uint8_t *origin = cities + first * 65;
        int16_t best = -1, score = -1;
        for (int16_t i = *count; i-- > 0;) {
            if (work[600 + i]) continue;
            const uint8_t *p = cities + 65 * i;
            int distance = w2d_lordsDistance(rmWord(origin), rmWord(origin + 2), rmWord(p), rmWord(p + 2));
            if (distance > 29 && distance < 71) {
                int16_t roll = w2d_scenarioDice(seed, 1, 1000, 0);
                if (roll > score) {
                    score = roll;
                    best = i;
                }
            }
        }
        if (best == -1) continue;
        work[600 + best] = 1;
        *from = first;
        *to = best;
        return 1;
    }
}
