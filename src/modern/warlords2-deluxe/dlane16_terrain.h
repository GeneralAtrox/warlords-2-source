#ifndef WARLORDS2_DELUXE_DLANE16_TERRAIN_H
#define WARLORDS2_DELUXE_DLANE16_TERRAIN_H

#include "movement.h"
#include "dlane16_calls.h"
#include <string.h>

/* The Deluxe random-map workspace (the far pointer ds:0x98b1), shared by every terrain pass.
   DOS forms each address in 16 bits, and the neighbour reads run one row past both ends of
   the 112 by 156 tile plane. */
enum {
    RM_WIDTH = 112, RM_HEIGHT = 156, RM_TILES = 0x6120,
    RM_OPEN = 0, RM_INSIDE = 1, RM_WATER = 2, RM_SHORE = 3, RM_FOREST = 4, RM_HILL = 5,
    RM_MOUNTAIN = 6, RM_PLAIN = 7, RM_MARSH = 8, RM_CITY = 10, RM_SITE = 11,
    RM_COASTS = 0x2c, RM_MOUNTAINS = 0x34, RM_HILLS = 0x36, RM_FOREST_SHARE = 0x3c,
    RM_CORNERS = 0x7c, RM_EDGES = 0x8c, RM_CORNER_STEPS = 0xac, RM_STEPS = 0xbc, RM_ROAD_STEPS = 0xdc,
    RM_EDGE_COUNTS = 0xfc, RM_EDGE_POINTS = 0x104, RM_FIRST = 0x244, RM_LAST = 0x254,
    RM_SHAPES = 0x264, RM_ROAD_SHAPES = 0x364, RM_TILE_SETS = 0x464,
    RM_FOREST_COUNT = 0x1f52, RM_FOREST_GOAL = 0x1f54, RM_PEAKS = 0x5dd6, RM_PEAK_COUNT = 0x611e,
    RM_PEAK_BYTES = 14, RM_SMALL = 1, RM_LARGE = 2
};

/* Words of ds:0x1104..0x1109. */
enum { COAST_DISTANCE, COAST_DEVIATION, COAST_MODE };

static inline uint8_t *rmTile(uint8_t *ws, int x, int y)
{
    return ws + (uint16_t)(RM_TILES + y * RM_WIDTH + x);
}

static inline int16_t rmWord(const uint8_t *at)
{
    int16_t value;
    memcpy(&value, at, sizeof value);
    return value;
}

static inline void rmPutWord(uint8_t *at, int value)
{
    int16_t word = (int16_t)value;
    memcpy(at, &word, sizeof word);
}

static inline W2DPoint rmPoint(const uint8_t *at)
{
    W2DPoint p;
    memcpy(&p, at, sizeof p);
    return p;
}

static inline void rmPutPoint(uint8_t *at, W2DPoint p)
{
    memcpy(at, &p, sizeof p);
}

static inline W2DPoint rmAdd(W2DPoint p, W2DPoint step, int count)
{
    p.x = (int16_t)(p.x + step.x * count);
    p.y = (int16_t)(p.y + step.y * count);
    return p;
}

/* One of the eight neighbour offsets, clockwise from north. */
static inline W2DPoint rmStep(const uint8_t *ws, int direction)
{
    return rmPoint(ws + RM_STEPS + direction * 4);
}

static inline int rmSame(W2DPoint a, W2DPoint b)
{
    return a.x == b.x && a.y == b.y;
}

/* dlane16_geometry.c */
void w2d_rmMakePoint(int16_t *p, int16_t x, int16_t y);
void w2d_rmGiveDirection(W2DPoint from, W2DPoint to, int16_t *step);
int16_t w2d_rmDistancePoints(W2DPoint a, W2DPoint b);
int16_t w2d_rmGiveEdge(W2DPoint p);
void w2d_rmGetRandomPoint5(const uint8_t *ws, uint32_t *seed, int16_t *step);
int16_t w2d_rmOutsideAdjoins(uint8_t *ws, int16_t x, int16_t y);
int16_t w2d_rmTypeAdjoins(uint8_t *ws, int16_t x, int16_t y, int16_t type);
int16_t w2d_rmPlainAdjoins(uint8_t *ws, int16_t x, int16_t y);
W2DPoint rmDirection(W2DPoint from, W2DPoint to);

/* dlane16_coast.c */
void w2d_rmCreateCoast(uint8_t *ws, int16_t *coast, uint32_t *seed, int16_t mode);
void w2d_rmSetupMapEdges(uint8_t *ws, int16_t *coast);
void w2d_rmGenerateCoastCorner(uint8_t *ws, const int16_t *coast, int16_t edge);
void w2d_rmCheckCoastCorners(uint8_t *ws);
void w2d_rmGenerateCoastEdge(uint8_t *ws, int16_t edge);
void w2d_rmJoinUpCoast(uint8_t *ws, uint32_t *seed);
void w2d_rmFillInLand(uint8_t *ws);
void w2d_rmJoinWithCrookedLine(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to);
void w2d_rmJoinWithStraightLine(uint8_t *ws, uint32_t *seed, W2DPoint from, W2DPoint to);
void w2d_rmCreateShore(uint8_t *ws);
void w2d_rmCreateExtraChannels(int16_t count);

#endif
