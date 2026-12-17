/* Hills and mountains of the Deluxe random map (W2.EXE 2.2.4, 8c5b). Each peak is a 14-byte record:
   point, size, number of joins and up to three joined peaks. */
#include "dlane16_relief.h"
#include "scenario_world.h"

enum { PEAK_SIZE = 4, PEAK_JOINS = 6, PEAK_JOINED = 8 };

static uint8_t *peak(uint8_t *ws, int i)
{
    return ws + RM_PEAKS + RM_PEAK_BYTES * i;
}

/* 8c5b:0000 */
void w2d_rmCreateHills(uint8_t *ws, uint32_t *seed)
{
    rmPutWord(ws + RM_PEAK_COUNT, 0);
    w2d_rmCreateMountainPoints(ws, seed);
    w2d_rmCreateHillPoints(ws, seed);
    w2d_rmJoinMountainsAndHills(ws, seed);
    w2d_rmApplyJoins(ws, seed);
    w2d_rmTidyMountains(ws, seed);
    w2d_rmPutHillsAroundMountains(ws);
}

static int enclosed(uint8_t *ws, int x, int y, uint8_t type)
{
    return *rmTile(ws, x, y + 1) == type && *rmTile(ws, x + 1, y) == type &&
           *rmTile(ws, x - 1, y) == type && *rmTile(ws, x, y - 1) == type;
}

/* 8c5b:0030. Closes single plain gaps, takes mountains off the shore, then widens
   chains that touch only at a corner. */
void w2d_rmTidyMountains(uint8_t *ws, uint32_t *seed)
{
    for (int x = 0; x < RM_WIDTH; ++x) {
        for (int y = 0; y < RM_HEIGHT; ++y) {
            uint8_t *tile = rmTile(ws, x, y);
            if (x && y && x != RM_WIDTH - 1 && y != RM_HEIGHT - 1 && *tile == RM_PLAIN) {
                if (enclosed(ws, x, y, RM_MOUNTAIN)) *tile = RM_MOUNTAIN;
                if (enclosed(ws, x, y, RM_HILL)) *tile = RM_HILL;
            }
            if (*tile == RM_MOUNTAIN && w2d_rmTypeAdjoins(ws, (int16_t)x, (int16_t)y, RM_SHORE)) *tile = RM_PLAIN;
        }
    }
    for (int x = 1; x < RM_WIDTH - 1; ++x) {
        for (int y = 1; y < RM_HEIGHT - 1; ++y) {
            if (*rmTile(ws, x, y) != RM_MOUNTAIN) continue;
            for (int side = 1; side >= -1; side -= 2) {
                uint8_t *low = rmTile(ws, x + side, y - 1), *high = rmTile(ws, x - side, y + 1);
                if (*rmTile(ws, x + side, y + 1) == RM_MOUNTAIN && *rmTile(ws, x - side, y - 1) == RM_MOUNTAIN &&
                    *low != RM_MOUNTAIN && *high != RM_MOUNTAIN) {
                    *(w2d_scenarioDice(seed, 1, 10, 0) <= 5 ? low : high) = RM_MOUNTAIN;
                    break;
                }
            }
        }
    }
}

/* 8c5b:0301. Only terrain sets with foothills (the first byte of terrinfo.dat) get them. */
void w2d_rmPutHillsAroundMountains(uint8_t *ws)
{
    if (!W2D_CALL(w2d_l16_terrainHasHills)()) return;
    for (int16_t x = 0; x < RM_WIDTH; ++x)
        for (int16_t y = 0; y < RM_HEIGHT; ++y) {
            uint8_t *tile = rmTile(ws, x, y);
            if (*tile != RM_MOUNTAIN && *tile != RM_HILL && w2d_rmTypeAdjoins(ws, x, y, RM_MOUNTAIN)) *tile = RM_HILL;
        }
}

static void scatter(uint8_t *ws, uint32_t *seed, int wanted, int16_t size, uint8_t type)
{
    for (int i = 0; i < wanted; ++i) {
        W2DPoint p;
        do {
            p.x = w2d_scenarioDice(seed, 1, RM_WIDTH, -1);
            p.y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
        } while (*rmTile(ws, p.x, p.y) != RM_PLAIN);
        *rmTile(ws, p.x, p.y) = type;
        int count = rmWord(ws + RM_PEAK_COUNT);
        rmPutPoint(peak(ws, count), p);
        rmPutWord(peak(ws, count) + PEAK_SIZE, size);
        rmPutWord(peak(ws, count) + PEAK_JOINS, 0);
        rmPutWord(ws + RM_PEAK_COUNT, count + 1);
    }
}

/* 8c5b:0377 */
void w2d_rmCreateHillPoints(uint8_t *ws, uint32_t *seed)
{
    scatter(ws, seed, rmWord(ws + RM_HILLS), RM_SMALL, RM_HILL);
}

/* 8c5b:0460 */
void w2d_rmCreateMountainPoints(uint8_t *ws, uint32_t *seed)
{
    scatter(ws, seed, rmWord(ws + RM_MOUNTAINS), RM_LARGE, RM_MOUNTAIN);
}

static int16_t nearestUnjoined(uint8_t *ws, int i, int joined)
{
    int16_t best = -1, least = 10000;
    for (int16_t k = 0; k < rmWord(ws + RM_PEAK_COUNT); ++k) {
        int known = k == i;
        for (int j = 0; j < joined; ++j) known |= rmWord(peak(ws, i) + PEAK_JOINED + 2 * j) == k;
        int16_t distance = w2d_rmDistancePoints(rmPoint(peak(ws, k)), rmPoint(peak(ws, i)));
        if (!known && distance < least) {
            least = distance;
            best = k;
        }
    }
    return best;
}

/* 8c5b:0549. A hill asks for none or one join, a mountain for up to three. */
void w2d_rmJoinMountainsAndHills(uint8_t *ws, uint32_t *seed)
{
    int count = rmWord(ws + RM_PEAK_COUNT);
    if (count <= 1) return;
    for (int i = 0; i < count; ++i) {
        uint8_t *p = peak(ws, i);
        int16_t joins = w2d_scenarioDice(seed, 1, rmWord(p + PEAK_SIZE) == RM_SMALL ? 2 : 4, -1);
        if (joins > count - 1) joins = (int16_t)(count - 1);
        rmPutWord(p + PEAK_JOINS, joins);
        for (int j = 0; j < joins; ++j) rmPutWord(p + PEAK_JOINED + 2 * j, nearestUnjoined(ws, i, j));
    }
}

/* 8c5b:06d2 */
void w2d_rmApplyJoins(uint8_t *ws, uint32_t *seed)
{
    int count = rmWord(ws + RM_PEAK_COUNT);
    if (count <= 1) return;
    for (int i = 0; i < count; ++i) {
        const uint8_t *p = peak(ws, i);
        int small = rmWord(p + PEAK_SIZE) == RM_SMALL, joins = rmWord(p + PEAK_JOINS);
        if (!joins) {
            if (small) w2d_rmSingleHill(ws, seed, rmPoint(p));
            else w2d_rmSingleMountain(ws, seed, rmPoint(p));
        }
        for (int j = 0; j < joins; ++j) {
            const uint8_t *other = peak(ws, rmWord(p + PEAK_JOINED + 2 * j));
            if (small && rmWord(other + PEAK_SIZE) == RM_SMALL) w2d_rmRangeHill(ws, seed, rmPoint(p), rmPoint(other));
            else w2d_rmRangeMountain(ws, seed, rmPoint(p), rmPoint(other));
        }
    }
}
