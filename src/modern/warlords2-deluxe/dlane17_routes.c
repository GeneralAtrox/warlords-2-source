#include "dlane17.h"
#include "dlane16_terrain.h"

static void setOwner(uint8_t *city, uint8_t *tiles, uint8_t owner)
{
    int first = 2 * (rmWord(city) + rmWord(city + 2) * RM_WIDTH) + 1;
    city[21] = owner;
    for (int i = 0; i < 4; ++i) {
        int pos = first + 2 * (i % 2 + i / 2 * RM_WIDTH);
        tiles[pos] = (uint8_t)((tiles[pos] & 0xf0) | (owner & 15));
    }
}

void w2d_buildCityRoutes(int16_t *side, const int16_t *count, uint8_t *cities,
    uint8_t *tiles, uint8_t *routes)
{
    int16_t saved = *side;
    int last = 0;
    memset(routes, 0xff, 600);
    memset(routes + 600, 0, 600);
    *side = 0;
    W2D_CALL(w2d_l17_setTerrain)(*side, 1);
    for (int16_t i = 0; i < *count; ++i) {
        uint8_t *city = cities + 65 * i;
        uint8_t owner = city[21];
        int pct = i * 20 / *count;
        uint8_t *row = routes + 6 * i;
        if (pct != last) {
            W2D_CALL(w2d_l17_routeProgress)((int16_t)(pct * 5));
            last = pct;
        }
        setOwner(city, tiles, (uint8_t)*side);
        W2D_CALL(w2d_l17_scan)(45, rmWord(city), rmWord(city + 2), 1, 0);
        if (!W2D_CALL(w2d_l17_rankRoutes)(i, row, row + 600)) {
            W2D_CALL(w2d_l17_scan)(60, rmWord(city), rmWord(city + 2), 1, 0);
            W2D_CALL(w2d_l17_rankRoutes)(i, row, row + 600);
        }
        setOwner(city, tiles, owner);
    }
    W2D_CALL(w2d_l17_routeProgress)(100);
    *side = saved;
}

int16_t w2d_rankCityRoutes(int16_t origin, uint8_t *list, uint8_t *cost, const int16_t *count,
    const uint8_t *cities, uint8_t *scratch)
{
    uint8_t ids[50], costs[50] = {0};
    int west = 0, east = 0, north = 0, south = 0;
    int16_t total = 0;
    W2DPoint home = rmPoint(cities + 65 * origin);
    memset(ids, 0xff, sizeof ids);
    for (int16_t i = *count; i-- > 0;) {
        int worst = -1, high, value;
        if (i == origin) continue;
        value = W2D_CALL(w2d_l17_approach)(i, scratch, scratch + 2, 0);
        if (rmWord(scratch) == -1) continue;
        ++total;
        high = value;
        for (int j = 0; j < 50; ++j) {
            if (ids[j] == 0xff) {
                worst = j;
                break;
            }
            if (costs[j] > high) {
                worst = j;
                high = costs[j];
            }
        }
        if (worst != -1) {
            ids[worst] = (uint8_t)i;
            costs[worst] = (uint8_t)value;
        }
    }
    for (int i = 0; i < 6; ++i) {
        int best = -1, low = 10000;
        W2DPoint p;
        for (int j = 50; j-- > 0;) {
            int value;
            if (ids[j] == 0xff) continue;
            p = rmPoint(cities + 65 * ids[j]);
            value = costs[j];
            if ((p.x < home.x && west > 2) || (p.x > home.x && east > 2) ||
                (p.y < home.y && north > 2) || (p.y > home.y && south > 2))
                value += 50;
            if (value < low) {
                best = j;
                low = value;
            }
        }
        if (best == -1) break;
        list[i] = ids[best];
        p = rmPoint(cities + 65 * ids[best]);
        west += p.x < home.x;
        east += p.x > home.x;
        north += p.y < home.y;
        south += p.y > home.y;
        cost[i] = costs[best];
        ids[best] = 0xff;
    }
    W2D_CALL(w2d_l17_unlock)();
    memset(scratch, 0, 4);
    return total;
}
