/* The ridge lines between the peaks of the Deluxe random map (W2.EXE 2.2.4, 8c5b). */
#include "dlane16_relief.h"
#include "scenario_world.h"

static W2DPoint clamped(W2DPoint p)
{
    W2D_CALL(w2d_l16_clampPoint)(&p.x, &p.y);
    return p;
}

/* The far end of a lone ridge: five to nine squares up and to the left. */
static W2DPoint spur(W2DPoint p, uint32_t *seed)
{
    p.x = (int16_t)(p.x + w2d_scenarioDice(seed, 1, 5, -10));
    p.y = (int16_t)(p.y + w2d_scenarioDice(seed, 1, 5, -10));
    return clamped(p);
}

/* 8c5b:0888 */
void w2d_rmSingleMountain(uint8_t *ws, uint32_t *seed, W2DPoint at)
{
    W2DPoint end = spur(at, seed);
    w2d_rmJoinHillsWithCrookedLine(ws, seed, at, end, w2d_scenarioDice(seed, 1, 2, 1), RM_MOUNTAIN);
}

/* 8c5b:08f1 */
void w2d_rmSingleHill(uint8_t *ws, uint32_t *seed, W2DPoint at)
{
    W2DPoint end = spur(at, seed);
    w2d_rmJoinHillsWithCrookedLine(ws, seed, at, end, w2d_scenarioDice(seed, 1, 2, 1), RM_HILL);
}

/* 8c5b:095a */
void w2d_rmRangeMountain(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to)
{
    w2d_rmJoinHillsWithCrookedLine(ws, seed, from, to, w2d_scenarioDice(seed, 1, 2, 1), RM_MOUNTAIN);
}

/* 8c5b:0982 */
void w2d_rmRangeHill(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to)
{
    w2d_rmJoinHillsWithCrookedLine(ws, seed, from, to, 3, RM_HILL);
}

static void raise(uint8_t *ws, W2DPoint p, uint8_t type)
{
    uint8_t *tile = rmTile(ws, p.x, p.y);
    if (*tile == RM_PLAIN || *tile == RM_HILL) *tile = type;
}

/* Only two coinciding ends give a step that is in no row. DOS then uses a local it never set. */
static int directionOf(const uint8_t *ws, W2DPoint step)
{
    int found = 0;
    for (int i = 0; i < 8; ++i)
        if (rmSame(step, rmStep(ws, i))) found = i;
    return found;
}

/* 8c5b:099d. Both shoulders come from the centre before it is clamped, and only the right-hand
   one is clamped itself: the left one can land beside the map. */
void w2d_rmJoinHillsWithCrookedLine(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to, int16_t width, int16_t type)
{
    W2DPoint heading = rmDirection(from, to);
    do {
        W2DPoint step = rmDirection(from, to);
        if (w2d_rmDistancePoints(from, to) >= 3) {
            int16_t roll = w2d_scenarioDice(seed, 1, 3, 0);
            if (roll == 2) step = heading;
            if (roll == 3) {
                int16_t turned[2] = {step.x, step.y};
                w2d_rmGetRandomPoint5(ws, seed, turned);
                step.x = turned[0];
                step.y = turned[1];
                heading = step;
            }
        }
        int direction = directionOf(ws, step);
        W2DPoint centre = rmAdd(from, step, 1);
        from = clamped(centre);
        raise(ws, from, (uint8_t)type);
        if (width == 2 || width == 3) {
            raise(ws, clamped(rmAdd(centre, rmStep(ws, (direction + 2) % 8), width - 1)), (uint8_t)type);
            raise(ws, rmAdd(centre, rmStep(ws, (direction + 6) % 8), width - 1), (uint8_t)type);
        }
    } while (!rmSame(from, to));
}
