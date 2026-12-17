#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"
#include "deluxe.h"

static int adjoining(uint8_t *ws, int x, int y, int16_t type)
{
    return w2d_rmTypeAdjoins(ws, (int16_t)x, (int16_t)y, type);
}

void w2d_rmSetupCity(int16_t number, int16_t *count, uint8_t *cities, uint8_t *ws,
    const int16_t *corner, uint32_t *seed)
{
    int x, y, tries = 0;
    (void)number;
    for (;;) {
        int valid = 1;
        x = w2d_scenarioDice(seed, 1, 102, 5);
        y = w2d_scenarioDice(seed, 1, 146, 5);
        for (int i = 0; i < 4; ++i) {
            int tx = x + corner[i], ty = y + corner[i + 4];
            int tile = *rmTile(ws, tx, ty);
            if (tile == RM_SHORE || tile == RM_WATER || tile == RM_CITY ||
                tile == RM_MOUNTAIN || tile == RM_HILL || adjoining(ws, tx, ty, RM_CITY) ||
                adjoining(ws, tx + 1, ty + 1, RM_CITY) || adjoining(ws, tx - 1, ty - 1, RM_CITY))
                valid = 0;
        }
        if (!valid)
            continue;
        if (tries++ >= 4 || adjoining(ws, x, y, RM_SHORE) || adjoining(ws, x + 1, y, RM_SHORE) ||
            adjoining(ws, x, y + 1, RM_SHORE) || adjoining(ws, x + 1, y + 1, RM_SHORE))
            break;
    }
    rmPutWord(cities + *count * 65, x);
    rmPutWord(cities + *count * 65 + 2, y);
    ++*count;
    for (int i = 0; i < 4; ++i)
        *rmTile(ws, x + corner[i], y + corner[i + 4]) = RM_CITY;
}

int16_t w2d_rmFindSite(int16_t type, int16_t *px, int16_t *py, int16_t *region,
    uint8_t *ws, uint32_t *seed)
{
    int16_t x, y;
    int found, attempts = 50;
    int next;
    if (*region == -1)
        *region = w2d_scenarioDice(seed, 1, 16, -1);
    do {
        x = w2d_scenarioDice(seed, 1, 20, (int16_t)((*region % 4) * 28 + 3));
        y = w2d_scenarioDice(seed, 1, 31, (int16_t)((*region / 4) * 39 + 3));
        found = *rmTile(ws, x, y) == type && !adjoining(ws, x, y, RM_CITY) &&
            !adjoining(ws, x, y, RM_SITE) && !adjoining(ws, x - 3, y, RM_SITE) &&
            !adjoining(ws, x + 3, y, RM_SITE) && !adjoining(ws, x, y - 3, RM_SITE) &&
            !adjoining(ws, x, y + 3, RM_SITE);
    } while (!found && --attempts);
    for (int attempt = 0; attempt < 50 && !found; ++attempt) {
        x = w2d_scenarioDice(seed, 1, 102, 5);
        y = w2d_scenarioDice(seed, 1, 146, 5);
        found = *rmTile(ws, x, y) == type && !adjoining(ws, x, y, RM_CITY) &&
            !adjoining(ws, x, y, RM_SITE);
    }
    if (!found) {
        /* DOS consumes an extra pair before the unrestricted search. */
        w2d_scenarioDice(seed, 1, 102, 5);
        w2d_scenarioDice(seed, 1, 146, 5);
        for (int attempt = 0; attempt < 50; ++attempt) {
            x = w2d_scenarioDice(seed, 1, 102, 5);
            y = w2d_scenarioDice(seed, 1, 146, 5);
            if (*rmTile(ws, x, y) != RM_CITY && *rmTile(ws, x, y) != RM_SITE)
                break;
        }
    }
    *px = x;
    *py = y;
    next = *region + 1;
    *region = (int16_t)(next % 16);
    return (int16_t)(next / 16);
}

static int16_t chooseCrossing(int16_t *work, int16_t n, int ports, const int16_t *count,
    const uint8_t *cities, uint32_t *seed)
{
    int16_t best = -1;
    int high = -1;
    if (work[200] == -1) {
        for (int i = n; i-- > 0;) {
            int16_t closest = 10000;
            if (ports && work[i] == -1)
                continue;
            for (int j = *count; j-- > 0;) {
                const uint8_t *c = cities + j * 65;
                int16_t dist = w2d_lordsDistance(work[i], work[50 + i], rmWord(c), rmWord(c + 2));
                if (dist < closest)
                    closest = dist;
            }
            work[200 + i] = closest;
        }
    }
    for (int i = n; i-- > 0;) {
        if (!work[150 + i] && (!ports || work[i] != -1)) {
            int16_t closest = 10000;
            for (int j = n; j-- > 0;) {
                int16_t dist;
                if (!work[150 + j])
                    continue;
                dist = w2d_lordsDistance(work[i], work[50 + i], work[j], work[50 + j]);
                if (dist < closest)
                    closest = dist;
            }
            work[250 + i] = closest;
        }
    }
    for (int16_t i = n; i-- > 0;) {
        if (!work[150 + i] && (ports ? work[i] != -1 : work[250 + i] > 9)) {
            int score = w2d_scenarioDice(seed, 1, 15, 1);
            if (work[200 + i] < 31)
                score += 30 - work[200 + i];
            if (score > high) {
                high = score;
                best = i;
            }
        }
    }
    return best;
}

int16_t w2d_rmConnectCities(uint32_t table, int16_t from, int16_t to,
    const uint8_t *cities, uint8_t *points)
{
    const uint8_t *a = cities + 65 * from;
    const uint8_t *b = cities + 65 * to;
    int16_t result = 0;
    if (W2D_CALL(w2d_l17_cityExit)(rmWord(a), rmWord(a + 2), points) &&
        W2D_CALL(w2d_l17_cityExit)(rmWord(b), rmWord(b + 2), points + 4) &&
        memcmp(points, points + 4, 4))
        result = W2D_CALL(w2d_l17_runRoad)(table, rmWord(points), rmWord(points + 2),
            rmWord(points + 4), rmWord(points + 6), 0);
    memset(points, 0, 8);
    return result;
}

int16_t w2d_rmChooseBridge(int16_t *work, int16_t n, const int16_t *count,
    const uint8_t *cities, uint32_t *seed)
{
    return chooseCrossing(work, n, 0, count, cities, seed);
}

int16_t w2d_rmChoosePort(int16_t *work, const int16_t *count, const uint8_t *cities, uint32_t *seed)
{
    return chooseCrossing(work, 50, 1, count, cities, seed);
}
