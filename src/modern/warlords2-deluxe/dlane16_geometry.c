/* Points, directions and neighbour tests of the Deluxe random-map generator (W2.EXE 2.2.4, 7ab4). */
#include "dlane16_terrain.h"
#include "scenario_world.h"
#include <stdlib.h>

/* 7ab4:0000 */
void w2d_rmMakePoint(int16_t *p, int16_t x, int16_t y)
{
    p[0] = x;
    p[1] = y;
}

/* 7ab4:102f. The slope is a double of two wrapped word differences; the octant limits are
   ds:0x111a..0x1139. The quadrant comes from the coordinates themselves, not the difference. */
void w2d_rmGiveDirection(W2DPoint from, W2DPoint to, int16_t *step)
{
    int16_t x = (int16_t)((to.x > from.x) - (to.x < from.x));
    int16_t y = (int16_t)((to.y > from.y) - (to.y < from.y));
    if (x && y) {
        double slope = (double)(int16_t)(to.y - from.y) / (int16_t)(to.x - from.x);
        if (slope >= 2.414) {
            y = x;
            x = 0;
        } else if (slope >= 0.414) {
            y = x;
        } else if (slope >= -0.414) {
            y = 0;
        } else {
            y = (int16_t)-x;
            if (slope < -2.414) x = 0;
        }
    }
    w2d_rmMakePoint(step, x, y);
}

W2DPoint rmDirection(W2DPoint from, W2DPoint to)
{
    int16_t step[2];
    w2d_rmGiveDirection(from, to, step);
    W2DPoint p = {step[0], step[1]};
    return p;
}

/* 7ab4:132c. The longer axis, unlike the straight-line w2d_lordsDistance. */
int16_t w2d_rmDistancePoints(W2DPoint a, W2DPoint b)
{
    int16_t x = (int16_t)abs((int16_t)(a.x - b.x)), y = (int16_t)abs((int16_t)(a.y - b.y));
    return x > y ? x : y;
}

/* 7ab4:1357. The west side wins every corner it touches, then north, then east. */
int16_t w2d_rmGiveEdge(W2DPoint p)
{
    if (p.x == 0) return 3;
    if (p.y == 0) return 0;
    if (p.x == RM_WIDTH - 1) return 1;
    if (p.y == RM_HEIGHT - 1) return 2;
    return -1;
}

/* 7ab4:138d. Turns by up to two eighths. Direction 0 can ask for entry -1, the last
   corner step before the table, and DOS reads it. */
void w2d_rmGetRandomPoint5(const uint8_t *ws, uint32_t *seed, int16_t *step)
{
    W2DPoint now = {step[0], step[1]};
    int16_t i = 0;
    while (i < 8 && !rmSame(now, rmStep(ws, i))) ++i;
    int16_t turned = (int16_t)(w2d_scenarioDice(seed, 1, 5, (int16_t)(i - 2)) % 8);
    now = rmStep(ws, turned);
    w2d_rmMakePoint(step, now.x, now.y);
}

/* 7ab4:140b. Only the four side neighbours pass water on. */
int16_t w2d_rmOutsideAdjoins(uint8_t *ws, int16_t x, int16_t y)
{
    uint8_t tile = *rmTile(ws, x, y);
    if (tile == RM_SHORE || tile == RM_INSIDE) return 0;
    if (tile == RM_OPEN && (x == 0 || y == 0 || x == RM_WIDTH - 1 || y == RM_HEIGHT - 1)) return 1;
    return *rmTile(ws, x + 1, y) == RM_WATER || *rmTile(ws, x - 1, y) == RM_WATER ||
           *rmTile(ws, x, y + 1) == RM_WATER || *rmTile(ws, x, y - 1) == RM_WATER;
}

/* 7ab4:158e. The tile is a signed byte. */
int16_t w2d_rmTypeAdjoins(uint8_t *ws, int16_t x, int16_t y, int16_t type)
{
    W2DPoint at = {x, y};
    for (int i = 0; i < 8; ++i) {
        W2DPoint p = rmAdd(at, rmStep(ws, i), 1);
        if (p.x >= 0 && p.y >= 0 && p.x < RM_WIDTH && p.y < RM_HEIGHT && (int8_t)*rmTile(ws, p.x, p.y) == type)
            return 1;
    }
    return 0;
}

/* 7ab4:14d6 is the same loop with the type fixed. */
int16_t w2d_rmPlainAdjoins(uint8_t *ws, int16_t x, int16_t y)
{
    return w2d_rmTypeAdjoins(ws, x, y, RM_PLAIN);
}
