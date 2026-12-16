#include "random_map.h"
#include "pilot_s.h"
#include "pilot_u.h"
#include "pilot_w.h"

static W2cPoint randomCell(W2cRandom *r)
{
    W2cPoint p;
    p.x = w2c_dice(r, 1, RM_WIDTH, -1);
    p.y = w2c_dice(r, 1, RM_HEIGHT, -1);
    return p;
}

static void cut(W2cTerrainPass *t, W2cPoint p, int dir, int radius, uint8_t tile)
{
    W2cPoint left = rmDelta(t->ws, (dir + 1) % 8);
    W2cPoint right = rmDelta(t->ws, (dir + 7) % 8);
    W2cPoint q = p;
    w2c_clampMapPoint(&q.x, &q.y);
    rmPaint(t, q, tile);
    for (int scale = 1; scale <= radius; ++scale) {
        q = rmOffset(p, left, scale);
        w2c_clampMapPoint(&q.x, &q.y);
        rmPaint(t, q, tile);
        q = rmOffset(p, right, scale);
        w2c_clampMapPoint(&q.x, &q.y);
        rmPaint(t, q, tile);
    }
}

void w2c_createRandomValley(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, int16_t big)
{
    W2cTerrainPass t = {r, ws, on, flags};
    W2cPoint p = randomCell(r);
    W2cPoint end = randomCell(r);
    while (!rmSame(p, end)) {
        W2cPoint step = w2c_rmDirection(p, end);
        uint8_t tile = *rmCell(ws, p);
        if (tile == RM_MOUNTAIN || (big && tile == RM_HILL))
            cut(&t, p, rmIndex(ws, step), 2, big ? RM_PLAIN : RM_HILL);
        p = rmOffset(p, step, 1);
    }
}

void w2c_createValleys(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    for (int i = 0; i < w2c_bridgeWord(ws, 0x40); ++i)
        w2c_createRandomValley(r, ws, on, flags, 0);
    for (int i = 0; i < w2c_bridgeWord(ws, 0x3e); ++i)
        w2c_createRandomValley(r, ws, on, flags, 1);
    w2c_randomMapSmoothTileFiveToSix(ws, on, flags);
    w2c_expandTerrainFive(ws, on, flags);
    w2c_markTilesNearTerrain6(ws, on, flags);
}

static W2cPoint seek(W2cTerrainPass *t, int low)
{
    W2cPoint p;
    for (int i = 0; i < 200; ++i) {
        p = randomCell(t->rng);
        int tile = *rmCell(t->ws, p);
        if (tile == low || tile == low + 1) break;
    }
    return p;
}

/* 4eb7:005d. Stop on the second sighting of water ahead. The terminal
   step still paints the full width and consumes the last direction roll. */
void w2c_createRandomRiver(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags,
                           int16_t big, int16_t stop, int16_t channel)
{
    W2cTerrainPass t = {r, ws, on, flags};
    W2cPoint p, end;
    int water = 0;
    if (channel) {
        p.x = 0;
        p.y = w2c_dice(r, 1, RM_HEIGHT, -1);
        end.x = RM_WIDTH - 1;
        end.y = w2c_dice(r, 1, RM_HEIGHT, -1);
    } else {
        p = seek(&t, RM_HILL);
        end = seek(&t, RM_WATER);
    }
    int done = rmSame(p, end);
    while (!done) {
        W2cPoint step = w2c_rmDirection(p, end);
        int dir = rmIndex(ws, step);
        W2cPoint next = rmOffset(p, step, 1);
        if (stop && *rmCell(ws, rmOffset(p, rmDelta(ws, dir), 1)) == RM_WATER) {
            done = water;
            water = 1;
        }
        cut(&t, p, dir, big ? (channel ? 3 : 2) : 1, RM_WATER);
        p = next;
        if (rmSame(p, end)) done = 1;
        int roll = w2c_dice(r, 1, 4, 0);
        if (roll == 2 || roll == 3)
            p = rmOffset(p, rmDelta(ws, (dir + (roll == 2 ? 2 : 6)) % 8), 1);
    }
}

void w2c_createExtraChannels(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, int16_t count)
{
    for (int i = 0; i < count; ++i)
        w2c_createRandomRiver(r, ws, on, flags, 1, 0, 1);
    w2c_smoothMapTerrain(r, on, flags, ws);
}

void w2c_createRivers(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    for (int i = 0; i < w2c_bridgeWord(ws, 0x3a); ++i)
        w2c_createRandomRiver(r, ws, on, flags, 0, 1, 0);
    for (int i = 0; i < w2c_bridgeWord(ws, 0x38); ++i)
        w2c_createRandomRiver(r, ws, on, flags, 1, 1, 0);
    w2c_smoothMapTerrain(r, on, flags, ws);
    w2c_convertTile2NearTypes5To7(ws, on, flags);
    w2c_randomMapSmoothHighlands(r, ws, on, flags);
    w2c_markTilesNearTerrain6(ws, on, flags);
    w2c_smoothMapTerrain(r, on, flags, ws);
    w2c_convertTile2NearTypes5To7(ws, on, flags);
}
