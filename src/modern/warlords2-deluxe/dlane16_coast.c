/* The Deluxe random-map coastline (W2.EXE 2.2.4, 7ab4). */
#include "dlane16_terrain.h"
#include "scenario_world.h"
#include <stdlib.h>

static void plain(uint8_t *ws, W2DPoint p)
{
    *rmTile(ws, p.x, p.y) = RM_PLAIN;
}

/* The callee draws from the game's own seed, the one passed around here. */
static W2DPoint wander(W2DPoint p, int16_t deviation, int16_t edge)
{
    W2D_CALL(w2d_l16_randomPointAround)(&p.x, &p.y, deviation, edge);
    return p;
}

static int onBorder(W2DPoint p)
{
    return p.x == 0 || p.y == 0 || p.x == RM_WIDTH - 1 || p.y == RM_HEIGHT - 1;
}

/* 7ab4:0018. mode 0 is four joined corners, 1 the usual continent, 2 a map that reaches its edges. */
void w2d_rmCreateCoast(uint8_t *ws, int16_t *coast, uint32_t *seed, int16_t mode)
{
    coast[COAST_MODE] = mode;
    w2d_rmSetupMapEdges(ws, coast);
    for (int16_t edge = 0; edge < 4; ++edge) w2d_rmGenerateCoastCorner(ws, coast, edge);
    w2d_rmCheckCoastCorners(ws);
    for (int16_t edge = 0; edge < 4; ++edge) w2d_rmGenerateCoastEdge(ws, edge);
    w2d_rmJoinUpCoast(ws, seed);
    w2d_rmFillInLand(ws);
    w2d_rmCreateShore(ws);
    if (w2d_scenarioDice(seed, 1, 100, 0) < 50) {
        w2d_rmCreateExtraChannels(w2d_scenarioDice(seed, 1, 3, -1));
        w2d_rmCreateShore(ws);
    }
}

/* 7ab4:00ab. Modes 0 and 1 pull the corners inwards along the sign tables ds:0x110a and 0x1112. */
void w2d_rmSetupMapEdges(uint8_t *ws, int16_t *coast)
{
    static const int8_t inward[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
    static const int8_t margin[3][4] = {{35, 50, 3, 7}, {20, 25, 4, 9}, {0, 0, 10, 16}};
    int16_t mode = coast[COAST_MODE];
    if (mode < 0 || mode > 2) return;
    const int8_t *row = margin[mode];
    coast[COAST_DISTANCE] = row[2];
    coast[COAST_DEVIATION] = row[3];
    if (mode == 2) return;
    for (int i = 0; i < 4; ++i) {
        W2DPoint p = rmPoint(ws + RM_CORNERS + 4 * i);
        p.x = (int16_t)(p.x + inward[i][0] * row[0]);
        p.y = (int16_t)(p.y + inward[i][1] * row[1]);
        rmPutPoint(ws + RM_CORNERS + 4 * i, p);
    }
    for (int i = 0; i < 4; ++i) {
        rmPutPoint(ws + RM_EDGES + 8 * i, rmPoint(ws + RM_CORNERS + 4 * i));
        rmPutPoint(ws + RM_EDGES + 8 * i + 4, rmPoint(ws + RM_CORNERS + (i + 1) % 4 * 4));
    }
}

/* 7ab4:029f. Two or fewer points leave the side on the map's own edge. */
void w2d_rmGenerateCoastCorner(uint8_t *ws, const int16_t *coast, int16_t edge)
{
    W2DPoint end[2];
    int moved = rmWord(ws + RM_COASTS + 2 * edge) > 2;
    for (int i = 0; i < 2; ++i) {
        end[i] = rmPoint(ws + RM_EDGES + 8 * edge + 4 * i);
        if (moved) {
            W2DPoint step = rmPoint(ws + RM_CORNER_STEPS + (edge + i) % 4 * 4);
            end[i] = wander(rmAdd(end[i], step, -coast[COAST_DISTANCE]), coast[COAST_DEVIATION],
                            coast[COAST_MODE] == 2);
            plain(ws, end[i]);
        }
    }
    rmPutPoint(ws + RM_FIRST + 4 * edge, end[0]);
    rmPutPoint(ws + RM_LAST + 4 * edge, end[1]);
}

/* 7ab4:0435. Uncrosses neighbouring sides by their slope to the centre. An unordered
   comparison (0/0) leaves them alone. */
void w2d_rmCheckCoastCorners(uint8_t *ws)
{
    for (int i = 0; i < 4; ++i) {
        uint8_t *last = ws + RM_LAST + 4 * i, *first = ws + RM_FIRST + (i + 1) % 4 * 4;
        W2DPoint a = rmPoint(last), b = rmPoint(first);
        float here = (float)((double)(int16_t)(56 - a.x) / (int16_t)(78 - a.y));
        float next = (float)((double)(int16_t)(56 - b.x) / (int16_t)(78 - b.y));
        if (next > here) {
            rmPutPoint(last, b);
            rmPutPoint(first, a);
        }
    }
}

/* 7ab4:0540. Twenty points at most for each side, their count in RM_EDGE_COUNTS. */
void w2d_rmGenerateCoastEdge(uint8_t *ws, int16_t edge)
{
    uint8_t *points = ws + RM_EDGE_POINTS + 80 * edge;
    W2DPoint at = rmPoint(ws + RM_FIRST + 4 * edge), end = rmPoint(ws + RM_LAST + 4 * edge);
    int wanted = rmWord(ws + RM_COASTS + 2 * edge), count = 1;
    rmPutPoint(points, at);
    if (wanted > 2 && !(onBorder(at) && onBorder(end))) {
        int16_t stride = (int16_t)(w2d_rmDistancePoints(end, at) / (wanted - 1));
        do {
            at = wander(rmAdd(at, rmDirection(at, end), stride), (int16_t)(stride / 2), 0);
            plain(ws, at);
            rmPutPoint(points + 4 * count++, at);
        } while (w2d_rmDistancePoints(end, at) >= stride && count < wanted - 1);
    }
    rmPutPoint(points + 4 * count++, end);
    rmPutWord(ws + RM_EDGE_COUNTS + 2 * edge, count);
}

static void joinPoints(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to)
{
    if (onBorder(from) && onBorder(to)) w2d_rmJoinWithStraightLine(ws, seed, from, to);
    else w2d_rmJoinWithCrookedLine(ws, seed, from, to);
}

/* 7ab4:0855. Each side also runs on to the first point of the next one. */
void w2d_rmJoinUpCoast(uint8_t *ws, uint32_t *seed)
{
    for (int edge = 0; edge < 4; ++edge) {
        const uint8_t *points = ws + RM_EDGE_POINTS + 80 * edge;
        int i = 0;
        for (; i < rmWord(ws + RM_EDGE_COUNTS + 2 * edge) - 1; ++i)
            joinPoints(ws, seed, rmPoint(points + 4 * i), rmPoint(points + 4 * i + 4));
        joinPoints(ws, seed, rmPoint(points + 4 * i), rmPoint(ws + RM_EDGE_POINTS + (edge + 1) % 4 * 80));
    }
}

static void flood(uint8_t *ws, int x, int y)
{
    if (w2d_rmOutsideAdjoins(ws, (int16_t)x, (int16_t)y)) *rmTile(ws, x, y) = RM_WATER;
}

/* 7ab4:0b04. The flood works in place, so the four sweep orders matter. */
void w2d_rmFillInLand(uint8_t *ws)
{
    uint8_t *tiles = ws + RM_TILES;
    for (int i = 0; i < RM_WIDTH * RM_HEIGHT; ++i) tiles[i] = tiles[i] == RM_PLAIN ? RM_SHORE : RM_OPEN;
    for (int pass = 0; pass < 2; ++pass) {
        for (int x = 0; x < RM_WIDTH; ++x)
            for (int y = 0; y < RM_HEIGHT; ++y) flood(ws, x, y);
        for (int y = 0; y < RM_HEIGHT; ++y)
            for (int x = 0; x < RM_WIDTH; ++x) flood(ws, x, y);
        for (int x = RM_WIDTH; x-- > 0;)
            for (int y = RM_HEIGHT; y-- > 0;) flood(ws, x, y);
        for (int y = RM_HEIGHT; y-- > 0;)
            for (int x = RM_WIDTH; x-- > 0;) flood(ws, x, y);
    }
    for (int i = 0; i < RM_WIDTH * RM_HEIGHT; ++i)
        if (tiles[i] != RM_WATER) tiles[i] = RM_PLAIN;
}

/* 7ab4:0ca6. Takes a step even when the ends coincide. A roll of 2 repeats the last heading. */
void w2d_rmJoinWithCrookedLine(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to)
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
        from = rmAdd(from, step, 1);
        W2D_CALL(w2d_l16_clampPoint)(&from.x, &from.y);
        plain(ws, from);
    } while (!rmSame(from, to));
}

static void runTo(uint8_t *ws, W2DPoint from, W2DPoint to)
{
    W2DPoint step = rmDirection(from, to);
    while (!rmSame(from, to)) {
        from = rmAdd(from, step, 1);
        W2D_CALL(w2d_l16_clampPoint)(&from.x, &from.y);
        plain(ws, from);
    }
}

/* 7ab4:0dac. Follows the map edge, around one corner at most. Both callers pass points
   on the border; for a point off it DOS can use a corner it never set. */
void w2d_rmJoinWithStraightLine(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to)
{
    int a = w2d_rmGiveEdge(from), b = w2d_rmGiveEdge(to), gap = abs(a - b);
    if (gap == 0) {
        runTo(ws, from, to);
    } else if (gap == 2) {
        w2d_rmJoinWithCrookedLine(ws, seed, from, to);
    } else {
        int corner = gap == 3 ? 0 : a > b ? a : b;
        W2DPoint turn = rmPoint(ws + RM_CORNERS + 4 * corner);
        runTo(ws, from, turn);
        runTo(ws, to, turn);
    }
}

/* 7ab4:0f6a. Shore comes from water only, so the in-place pass cannot spread. */
void w2d_rmCreateShore(uint8_t *ws)
{
    for (int16_t x = 0; x < RM_WIDTH; ++x)
        for (int16_t y = 0; y < RM_HEIGHT; ++y)
            if (*rmTile(ws, x, y) == RM_WATER &&
                (w2d_rmPlainAdjoins(ws, x, y) || w2d_rmTypeAdjoins(ws, x, y, RM_HILL) ||
                 w2d_rmTypeAdjoins(ws, x, y, RM_MOUNTAIN)))
                *rmTile(ws, x, y) = RM_SHORE;
}

/* 7ab4:100b */
void w2d_rmCreateExtraChannels(int16_t count)
{
    for (int16_t i = 0; i < count; ++i) W2D_CALL(w2d_l16_createRandomRiver)(1, 0, 1);
    W2D_CALL(w2d_l16_tidyRivers)();
}
