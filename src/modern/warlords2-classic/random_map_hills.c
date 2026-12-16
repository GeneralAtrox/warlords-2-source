#include "random_map.h"
#include "pilot_f.h"
#include "pilot_s.h"
#include "pilot_v.h"
#include "pilot_w.h"

static void ridge(W2cTerrainPass *t, W2cPoint p, uint8_t type)
{
    uint8_t v = *rmCell(t->ws, p);
    if (v == RM_PLAIN || v == RM_HILL) rmPaint(t, p, type);
}

/* 4d71:09a7 computes both shoulders before clamping the centre.
   Only the positive shoulder is clamped by the DOS code. */
void w2c_joinHillsWithCrookedLine(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a, W2cPoint b, int16_t width, int16_t type)
{
    W2cTerrainPass pass = {r, ws, on, flags};
    W2cPoint previous = w2c_rmDirection(a, b);
    int dir = 0;
    do {
        W2cPoint step = w2c_rmCrookedStep(&pass, a, b, &previous);
        W2cPoint raw = rmOffset(a, step, 1);
        int found = rmIndex(ws, step);
        if (found >= 0) dir = found;
        a = raw;
        w2c_clampMapPoint(&a.x, &a.y);
        ridge(&pass, a, (uint8_t)type);
        if (width == 2 || width == 3) {
            W2cPoint left = rmOffset(raw, rmDelta(ws, (dir + 2) % 8), width - 1);
            W2cPoint right = rmOffset(raw, rmDelta(ws, (dir + 6) % 8), width - 1);
            w2c_clampMapPoint(&left.x, &left.y);
            ridge(&pass, left, (uint8_t)type);
            ridge(&pass, right, (uint8_t)type);
        }
    } while (!rmSame(a, b));
}

static W2cPoint endpoint(W2cRandom *r, W2cPoint p)
{
    p.x = (int16_t)(p.x + w2c_dice(r, 1, 5, -10));
    p.y = (int16_t)(p.y + w2c_dice(r, 1, 5, -10));
    w2c_clampMapPoint(&p.x, &p.y);
    return p;
}

void w2c_rangeMountain(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a, W2cPoint b)
{
    w2c_joinHillsWithCrookedLine(r, ws, on, flags, a, b, w2c_dice(r, 1, 2, 1), RM_MOUNTAIN);
}

void w2c_singleMountain(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a)
{
    w2c_rangeMountain(r, ws, on, flags, a, endpoint(r, a));
}

void w2c_singleHill(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a)
{
    W2cPoint b = endpoint(r, a);
    w2c_joinHillsWithCrookedLine(r, ws, on, flags, a, b, w2c_dice(r, 1, 2, 1), RM_HILL);
}

void w2c_rangeHill(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a, W2cPoint b)
{
    w2c_joinHillsWithCrookedLine(r, ws, on, flags, a, b, 3, RM_HILL);
}

/* 4d71:06d2. The type word belongs to the point, not its terrain cell. */
void w2c_applyJoins(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    int count = w2c_bridgeWord(ws, 0x611e);
    if (count <= 1) return;
    for (int i = 0; i < count; ++i) {
        unsigned at = 0x5dd6 + 14u * i;
        W2cPoint a = w2c_bridgePoint(ws, at);
        int hill = w2c_bridgeWord(ws, at + 4) == 1;
        int n = w2c_bridgeWord(ws, at + 6);
        if (!n) {
            if (hill) w2c_singleHill(r, ws, on, flags, a);
            else w2c_singleMountain(r, ws, on, flags, a);
        }
        for (int j = 0; j < n; ++j) {
            int target = w2c_bridgeWord(ws, at + 8 + 2u * j);
            unsigned other = 0x5dd6 + 14u * target;
            W2cPoint b = w2c_bridgePoint(ws, other);
            if (hill && w2c_bridgeWord(ws, other + 4) == 1) w2c_rangeHill(r, ws, on, flags, a, b);
            else w2c_rangeMountain(r, ws, on, flags, a, b);
        }
    }
}

void w2c_createHills(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    w2c_bridgePut(ws, 0x611e, 0);
    w2c_scatterSeedTilesOnLand(r, ws, on, flags);
    w2c_randomMapSeedTileFive(r, ws, on, flags);
    w2c_linkRandomMapNodes(r, ws);
    w2c_applyJoins(r, ws, on, flags);
    w2c_randomMapSmoothHighlands(r, ws, on, flags);
    w2c_markTilesNearTerrain6(ws, on, flags);
}
