/* The Deluxe generator uses the scenario generator for every point. The
   valley and river passes share a heading table, including the two banks
   at one eighth of a turn to either side of the direction of travel. */
#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"

void w2d_rmRandomPointAround(int16_t *x, int16_t *y, int16_t spread, int16_t snap, uint32_t *seed)
{
    int sign = w2d_scenarioDice(seed, 1, 3, -2);
    *x = (int16_t)(*x + sign * w2d_scenarioDice(seed, 1, spread, 0));
    sign = w2d_scenarioDice(seed, 1, 3, -2);
    *y = (int16_t)(*y + sign * w2d_scenarioDice(seed, 1, spread, 0));
    if (w2d_scenarioDice(seed, 1, 100, 0) < 30 && snap) {
        int left = *x, top = *y;
        int right = (int16_t)(111 - left), bottom = (int16_t)(155 - top);
        if (left <= top && left <= right && left <= bottom) *x = 0;
        if (top <= left && top <= right && top <= bottom) *y = 0;
        if (right <= top && right <= left && right <= bottom) *x = 111;
        if (bottom <= top && bottom <= left && bottom <= right) *y = 155;
    }
    W2D_CALL(w2d_l17_clampPoint)(x, y);
}

static W2DPoint randomCell(uint32_t *seed)
{
    W2DPoint p;
    p.x = w2d_scenarioDice(seed, 1, RM_WIDTH, -1);
    p.y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
    return p;
}

static int heading(const uint8_t *ws, W2DPoint step)
{
    int found = -1;
    for (int i = 0; i < 8; ++i)
        if (rmSame(step, rmStep(ws, i))) found = i;
    return found;
}

static void crossSection(uint8_t *ws, W2DPoint p, int dir, int radius, uint8_t type)
{
    W2DPoint centre = p;
    if ((unsigned)p.x >= RM_WIDTH || (unsigned)p.y >= RM_HEIGHT)
        W2D_CALL(w2d_l17_clampPoint)(&centre.x, &centre.y);
    *rmTile(ws, centre.x, centre.y) = type;
    for (int distance = 1; distance <= radius; ++distance) {
        for (int side = 1; side <= 7; side += 6) {
            W2DPoint q = rmAdd(p, rmStep(ws, (dir + side) % 8), distance);
            if ((unsigned)q.x >= RM_WIDTH || (unsigned)q.y >= RM_HEIGHT)
                W2D_CALL(w2d_l17_clampPoint)(&q.x, &q.y);
            *rmTile(ws, q.x, q.y) = type;
        }
    }
}

void w2d_rmCreateRandomValley(int16_t big, uint8_t *ws, uint32_t *seed)
{
    W2DPoint p = randomCell(seed);
    W2DPoint end = randomCell(seed);
    while (!rmSame(p, end)) {
        W2DPoint step = rmDirection(p, end);
        uint8_t value = *rmTile(ws, p.x, p.y);
        if (value == RM_MOUNTAIN || (big && value == RM_HILL))
            crossSection(ws, p, heading(ws, step), 2, big ? RM_PLAIN : RM_HILL);
        p = rmAdd(p, step, 1);
    }
}

void w2d_rmCreateValleys(const uint8_t *ws)
{
    for (int i = 0; i < rmWord(ws + 0x40); ++i) W2D_CALL(w2d_l17_valley)(0);
    for (int i = 0; i < rmWord(ws + 0x3e); ++i) W2D_CALL(w2d_l17_valley)(1);
    W2D_CALL(w2d_l17_valleyPeaks)();
    W2D_CALL(w2d_l17_valleyHills)();
    W2D_CALL(w2d_l17_surroundPeaks)();
}

static W2DPoint seekTerrain(uint8_t *ws, uint32_t *seed, int type)
{
    W2DPoint p;
    for (int i = 0; i < 200; ++i) {
        p = randomCell(seed);
        uint8_t tile = *rmTile(ws, p.x, p.y);
        if (tile == type || tile == type + 1) break;
    }
    return p;
}

/* a716:005f. A second sighting of water stops the next iteration.
   The switch table at 066b maps rolls 2 and 3 to opposite turns. */
void w2d_rmCreateRandomRiver(int16_t big, int16_t stop, int16_t channel, uint8_t *ws, uint32_t *seed)
{
    W2DPoint p, end;
    if (channel) {
        p.x = 0;
        p.y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
        end.x = RM_WIDTH - 1;
        end.y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
    } else {
        p = seekTerrain(ws, seed, RM_HILL);
        end = seekTerrain(ws, seed, RM_WATER);
    }
    int done = rmSame(p, end), seen = 0;
    while (!done) {
        W2DPoint step = rmDirection(p, end);
        int dir = heading(ws, step);
        if (stop) {
            W2DPoint ahead = rmAdd(p, rmStep(ws, dir), 1);
            if (*rmTile(ws, ahead.x, ahead.y) == RM_WATER) {
                done = seen;
                seen = 1;
            }
        }
        crossSection(ws, p, dir, big ? (channel ? 3 : 2) : 1, RM_WATER);
        p = rmAdd(p, step, 1);
        if (rmSame(p, end)) done = 1;
        int turn = w2d_scenarioDice(seed, 1, 4, 0);
        if (turn == 2 || turn == 3)
            p = rmAdd(p, rmStep(ws, (dir + (turn == 2 ? 2 : 6)) % 8), 1);
    }
}

void w2d_rmCreateRivers(const uint8_t *ws)
{
    for (int i = 0; i < rmWord(ws + 0x3a); ++i) W2D_CALL(w2d_l17_river)(0, 1, 0);
    for (int i = 0; i < rmWord(ws + 0x38); ++i) W2D_CALL(w2d_l17_river)(1, 1, 0);
    W2D_CALL(w2d_l17_tidyRivers)();
    W2D_CALL(w2d_l17_shore)();
    W2D_CALL(w2d_l17_tidyPeaks)();
    W2D_CALL(w2d_l17_surroundPeaks)();
    W2D_CALL(w2d_l17_tidyRivers)();
    W2D_CALL(w2d_l17_shore)();
}

static int wet(uint8_t tile)
{
    return tile == RM_WATER || tile == RM_SHORE;
}

static int bank(uint8_t tile)
{
    return tile == RM_HILL || tile == RM_FOREST || tile == RM_PLAIN;
}

/* Three distinct in-place scans. The first intentionally sees the
   surrounding workspace bytes at the outermost cells. */
void w2d_rmTidyRivers(uint8_t *ws, uint32_t *seed)
{
    for (int x = 0; x < RM_WIDTH; ++x) {
        for (int y = 0; y < RM_HEIGHT; ++y) {
            uint8_t *p = rmTile(ws, x, y);
            if (*p != RM_PLAIN && *p != RM_HILL && *p != RM_MOUNTAIN) continue;
            if (wet(p[112]) + wet(p[-112]) + wet(p[1]) + wet(p[-1]) >= 3) *p = RM_WATER;
        }
    }
    for (int16_t x = 0; x < RM_WIDTH; ++x) {
        for (int16_t y = 0; y < RM_HEIGHT; ++y) {
            uint8_t *p = rmTile(ws, x, y);
            if (*p == RM_SHORE && !w2d_rmTypeAdjoins(ws, x, y, RM_PLAIN) &&
                !w2d_rmTypeAdjoins(ws, x, y, RM_HILL) && !w2d_rmTypeAdjoins(ws, x, y, RM_MOUNTAIN))
                *p = RM_WATER;
        }
    }
    for (int x = 1; x < 111; ++x) {
        for (int y = 1; y < 155; ++y) {
            uint8_t *p = rmTile(ws, x, y);
            if (!wet(*p)) continue;
            if (wet(p[113]) && wet(p[-113]) && bank(p[-111]) && bank(p[111]))
                p[w2d_scenarioDice(seed, 1, 10, 0) < 5 ? -111 : 111] = RM_SHORE;
            else if (wet(p[111]) && wet(p[-111]) && bank(p[-113]) && bank(p[113]))
                p[w2d_scenarioDice(seed, 1, 10, 0) < 5 ? -113 : 113] = RM_SHORE;
        }
    }
}
