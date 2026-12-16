#include "random_map.h"
#include "pilot_j.h"
#include "pilot_s.h"
#include "pilot_v.h"
#include <stdlib.h>

/* 4c49:0dd0 stores the x87 quotient to a double before comparing it with
   the four constants at DS:0292..02a9. Subtractions are signed words. */
void w2c_giveDirection(int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t *step)
{
    int16_t dx = (int16_t)((tx > x) - (tx < x));
    int16_t dy = (int16_t)((ty > y) - (ty < y));
    if (tx != x && ty != y) {
        double m = (double)(int16_t)(ty - y) / (int16_t)(tx - x);
        if (m >= 2.414) {
            dy = dx;
            dx = 0;
        } else if (m >= 0.414) {
            dy = dx;
        } else if (m >= -0.414) {
            dy = 0;
        } else {
            dy = (int16_t)-dx;
            if (m < -2.414) dx = 0;
        }
    }
    step[0] = dx;
    step[1] = dy;
}

W2cPoint w2c_rmDirection(W2cPoint a, W2cPoint b)
{
    int16_t step[2];
    w2c_giveDirection(a.x, a.y, b.x, b.y, step);
    W2cPoint d = {step[0], step[1]};
    return d;
}

static int16_t distance(W2cPoint a, W2cPoint b)
{
    return w2c_chebyshevDistance(a.x, a.y, b.x, b.y);
}

W2cPoint w2c_rmCrookedStep(W2cTerrainPass *t, W2cPoint a, W2cPoint b, W2cPoint *last)
{
    W2cPoint d = w2c_rmDirection(a, b);
    if (distance(a, b) >= 3) {
        int16_t roll = w2c_dice(t->rng, 1, 3, 0);
        if (roll == 2) return *last;
        if (roll == 3) {
            int16_t pair[2] = {d.x, d.y};
            w2c_turnDirectionAtRandom(t->rng, pair, t->ws);
            d.x = pair[0];
            d.y = pair[1];
            *last = d;
        }
    }
    return d;
}

/* 4c49:0a0e takes one step even for coincident endpoints. */
void w2c_joinWithCrookedLine(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a, W2cPoint b)
{
    W2cTerrainPass pass = {r, ws, on, flags};
    W2cPoint last = w2c_rmDirection(a, b);
    do {
        a = rmOffset(a, w2c_rmCrookedStep(&pass, a, b, &last), 1);
        w2c_clampMapPoint(&a.x, &a.y);
        rmPaint(&pass, a, RM_PLAIN);
    } while (!rmSame(a, b));
}

static void alongEdge(W2cTerrainPass *t, W2cPoint a, W2cPoint b)
{
    W2cPoint step = w2c_rmDirection(a, b);
    while (!rmSame(a, b)) {
        a = rmOffset(a, step, 1);
        w2c_clampMapPoint(&a.x, &a.y);
        rmPaint(t, a, RM_PLAIN);
    }
}

/* 4c49:0b0e. Both lines run towards the corner. */
void w2c_joinWithStraightLine(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, W2cPoint a, W2cPoint b)
{
    W2cTerrainPass pass = {r, ws, on, flags};
    int first = w2c_mapEdgeSide(a.x, a.y), second = w2c_mapEdgeSide(b.x, b.y);
    int gap = abs(first - second);
    if (!gap) alongEdge(&pass, a, b);
    else if (gap == 2) w2c_joinWithCrookedLine(r, ws, on, flags, a, b);
    else {
        unsigned corner = gap == 3 ? 0 : (unsigned)(first > second ? first : second);
        W2cPoint p = w2c_bridgePoint(ws, 0x7c + corner * 4);
        alongEdge(&pass, a, p);
        alongEdge(&pass, b, p);
    }
}

static int border(W2cPoint p)
{
    return p.x == 0 || p.y == 0 || p.x == RM_WIDTH - 1 || p.y == RM_HEIGHT - 1;
}

/* 4c49:02f9. Twenty four-byte points per side, count at FC. */
void w2c_generateCoastEdge(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, unsigned edge)
{
    W2cTerrainPass pass = {r, ws, on, flags};
    unsigned base = 0x104 + edge * 80, size = 0xfc + edge * 2;
    int n = w2c_bridgeWord(ws, 0x2c + 2 * edge);
    W2cPoint a = w2c_bridgePoint(ws, 0x244 + 4 * edge);
    W2cPoint b = w2c_bridgePoint(ws, 0x254 + 4 * edge);
    int16_t count = 1;
    w2c_bridgePutPoint(ws, base, a);
    w2c_bridgePut(ws, size, count);
    if (n >= 3 && !(border(a) && border(b))) {
        int stride = distance(b, a) / (n - 1);
        do {
            a = rmOffset(a, w2c_rmDirection(a, b), stride);
            w2c_wanderMapPoint(r, &a.x, &a.y, (int16_t)(stride / 2), 0);
            rmPaint(&pass, a, RM_PLAIN);
            w2c_bridgePutPoint(ws, base + 4u * count, a);
            w2c_bridgePut(ws, size, ++count);
        } while (distance(b, a) >= stride && count < n - 1);
    }
    w2c_bridgePutPoint(ws, base + 4u * count, b);
    w2c_bridgePut(ws, size, ++count);
}

/* 4c49:05c7 includes the closing segment from each side to the next. */
void w2c_joinUpCoast(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    for (unsigned side = 0; side < 4; ++side) {
        unsigned base = 0x104 + 80 * side;
        int count = w2c_bridgeWord(ws, 0xfc + 2 * side);
        for (int i = 0; i < count; ++i) {
            unsigned at = base + 4u * i;
            unsigned next = i + 1 < count ? at + 4 : 0x104 + 80 * ((side + 1) % 4);
            W2cPoint a = w2c_bridgePoint(ws, at);
            W2cPoint b = w2c_bridgePoint(ws, next);
            if (border(a) && border(b)) w2c_joinWithStraightLine(r, ws, on, flags, a, b);
            else w2c_joinWithCrookedLine(r, ws, on, flags, a, b);
        }
    }
}

static void outside(uint8_t *ws, int16_t x, int16_t y)
{
    if (w2c_mapWorkspaceShoreTile(x, y, ws)) ws[RM_TILES + y * RM_WIDTH + x] = RM_WATER;
}

/* 4c49:0867. In-place propagation, including the two reverse sweeps. */
void w2c_fillInLand(uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    for (int i = RM_TILES; i < RM_BYTES; ++i)
        ws[i] = ws[i] == RM_PLAIN ? RM_SHORE : 0;
    for (int pass = 0; pass < 2; ++pass) {
        for (int16_t x = 0; x < RM_WIDTH; ++x)
            for (int16_t y = 0; y < RM_HEIGHT; ++y) outside(ws, x, y);
        for (int16_t y = 0; y < RM_HEIGHT; ++y)
            for (int16_t x = 0; x < RM_WIDTH; ++x) outside(ws, x, y);
        for (int16_t x = RM_WIDTH; x-- > 0;)
            for (int16_t y = RM_HEIGHT; y-- > 0;) outside(ws, x, y);
        for (int16_t y = RM_HEIGHT; y-- > 0;)
            for (int16_t x = RM_WIDTH; x-- > 0;) outside(ws, x, y);
    }
    for (int i = RM_TILES; i < RM_BYTES; ++i)
        if (ws[i] != RM_WATER) ws[i] = RM_PLAIN;
    w2c_redrawWholeMiniMap(on, flags, ws);
}

void w2c_createCoast(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    for (int16_t i = 0; i < 4; ++i)
        w2c_setPlayerMapCoordinates(r, i, ws, on, flags);
    w2c_mapWorkspaceOrderCornerPairs(ws);
    for (unsigned i = 0; i < 4; ++i) w2c_generateCoastEdge(r, ws, on, flags, i);
    w2c_joinUpCoast(r, ws, on, flags);
    w2c_fillInLand(ws, on, flags);
    w2c_convertTile2NearTypes5To7(ws, on, flags);
    if (w2c_dice(r, 1, 100, 0) < 50)
        w2c_createExtraChannels(r, ws, on, flags, w2c_dice(r, 1, 3, -1));
    w2c_convertTile2NearTypes5To7(ws, on, flags);
}
