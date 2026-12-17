/* Forests and marshes of the Deluxe random map (W2.EXE 2.2.4, 87a1 and 9690). */
#include "dlane16_relief.h"
#include "scenario_world.h"

/* 87a1:0000 */
void w2d_rmCreateForest(uint8_t *ws, uint32_t *seed)
{
    w2d_rmHowMuchForest(ws);
    while (!w2d_rmEnoughForest(ws)) {
        w2d_rmGenerateNewForest(ws, seed);
        w2d_rmTidyForest(ws, seed);
    }
}

/* 87a1:0021. The goal is a percentage of the plains, hills and mountains. */
void w2d_rmHowMuchForest(uint8_t *ws)
{
    int land = 0;
    for (int i = 0; i < RM_WIDTH * RM_HEIGHT; ++i) {
        uint8_t tile = ws[RM_TILES + i];
        land += tile == RM_PLAIN || tile == RM_HILL || tile == RM_MOUNTAIN;
    }
    rmPutWord(ws + RM_FOREST_GOAL, land / 100 * rmWord(ws + RM_FOREST_SHARE));
    rmPutWord(ws + RM_FOREST_COUNT, 0);
}

/* 87a1:00a5 */
int16_t w2d_rmEnoughForest(const uint8_t *ws)
{
    return rmWord(ws + RM_FOREST_COUNT) >= rmWord(ws + RM_FOREST_GOAL);
}

static void plant(uint8_t *ws, int x, int y)
{
    uint8_t *tile = rmTile(ws, x, y);
    if (*tile != RM_PLAIN) return;
    *tile = RM_FOREST;
    rmPutWord(ws + RM_FOREST_COUNT, rmWord(ws + RM_FOREST_COUNT) + 1);
}

static W2DPoint plantBeyond(uint8_t *ws, W2DPoint p, int direction)
{
    p = rmAdd(p, rmStep(ws, direction), 1);
    W2D_CALL(w2d_l16_clampPoint)(&p.x, &p.y);
    plant(ws, p.x, p.y);
    return p;
}

/* 87a1:00c7. Eight branches from a random plain; each narrows as it goes outwards. */
void w2d_rmGenerateNewForest(uint8_t *ws, uint32_t *seed)
{
    W2DPoint centre;
    int16_t length[8];
    do {
        centre.x = w2d_scenarioDice(seed, 1, RM_WIDTH, -1);
        centre.y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
    } while (*rmTile(ws, centre.x, centre.y) != RM_PLAIN);
    int small = w2d_scenarioDice(seed, 1, 100, 0) < 65;
    int spread = small ? 4 : 6, base = small ? 2 : 4;
    for (int i = 0; i < 8; ++i)
        length[i] = small ? w2d_scenarioDice(seed, 1, 8, 2) : w2d_scenarioDice(seed, 1, 10, 5);
    plant(ws, centre.x, centre.y);
    for (int direction = 0; direction < 8; ++direction) {
        W2DPoint p = centre;
        for (int i = 1; i <= length[direction]; ++i) {
            p = plantBeyond(ws, p, direction);
            int16_t right = w2d_scenarioDice(seed, 1, (int16_t)(spread - i / 2), (int16_t)(base - i / 4));
            int16_t left = w2d_scenarioDice(seed, 1, (int16_t)(spread - i / 2), (int16_t)(base - i / 3));
            W2DPoint side = p;
            for (int k = 0; k < right; ++k) side = plantBeyond(ws, side, (direction + 2) % 8);
            side = p;
            for (int k = 0; k < left; ++k) side = plantBeyond(ws, side, (direction + 6) % 8);
        }
    }
}

static int isForest(uint8_t *ws, int x, int y)
{
    return *rmTile(ws, x, y) == RM_FOREST;
}

static int plantable(uint8_t tile)
{
    return tile == RM_HILL || tile == RM_SHORE || tile == RM_PLAIN;
}

/* 87a1:03de. Fills plains with forest on three sides (the rows beside the map are read too), then
   widens forests that touch only at a corner. The second pass does not count what it plants. */
void w2d_rmTidyForest(uint8_t *ws, uint32_t *seed)
{
    for (int x = 0; x < RM_WIDTH; ++x)
        for (int y = 0; y < RM_HEIGHT; ++y)
            if (isForest(ws, x, y + 1) + isForest(ws, x, y - 1) + isForest(ws, x + 1, y) + isForest(ws, x - 1, y) >= 3)
                plant(ws, x, y);
    for (int x = 1; x < RM_WIDTH - 1; ++x) {
        for (int y = 1; y < RM_HEIGHT - 1; ++y) {
            if (!isForest(ws, x, y)) continue;
            for (int side = 1; side >= -1; side -= 2) {
                uint8_t *low = rmTile(ws, x + side, y - 1), *high = rmTile(ws, x - side, y + 1);
                if (isForest(ws, x + side, y + 1) && isForest(ws, x - side, y - 1) && plantable(*low) && plantable(*high)) {
                    *(w2d_scenarioDice(seed, 1, 10, 0) < 5 ? low : high) = RM_FOREST;
                    break;
                }
            }
        }
    }
}

/* 9690:0000 */
void w2d_rmCreateMarsh(uint8_t *ws, uint32_t *seed)
{
    int16_t count = w2d_scenarioDice(seed, 1, 3, 0);
    for (int i = 0; i < count; ++i) w2d_rmNewMarsh(ws, seed);
}

/* 9690:002c. Each coordinate rolls its own distance and then its own direction. */
void w2d_rmGrowMarsh(uint8_t *ws, uint32_t *seed, W2DPoint at)
{
    int16_t count = w2d_scenarioDice(seed, 1, 5, 3);
    for (int i = 0; i < count; ++i) {
        W2DPoint p;
        int16_t distance = w2d_scenarioDice(seed, 1, 3, 0);
        p.x = rmAdd(at, rmStep(ws, w2d_scenarioDice(seed, 1, 8, -1)), distance).x;
        distance = w2d_scenarioDice(seed, 1, 3, 0);
        p.y = rmAdd(at, rmStep(ws, w2d_scenarioDice(seed, 1, 8, -1)), distance).y;
        W2D_CALL(w2d_l16_clampPoint)(&p.x, &p.y);
        uint8_t *tile = rmTile(ws, p.x, p.y);
        if (*tile == RM_PLAIN) *tile = RM_MARSH;
    }
}

/* 9690:00fb. Looks for a plain near the shore; the fifth plain it tries will do anyway. */
void w2d_rmNewMarsh(uint8_t *ws, uint32_t *seed)
{
    static const int8_t patch[5][2] = {{0, 0}, {1, 1}, {-1, -1}, {-1, 1}, {1, -1}};
    W2DPoint p;
    int found = 0;
    for (int tries = 0; !found;) {
        p.x = w2d_scenarioDice(seed, 1, 102, 5);
        p.y = w2d_scenarioDice(seed, 1, 146, 5);
        if (*rmTile(ws, p.x, p.y) != RM_PLAIN) continue;
        if (tries++ >= 4) break;
        for (int i = 0; i < 4; ++i)
            found |= w2d_rmTypeAdjoins(ws, (int16_t)(p.x + (i & 1)), (int16_t)(p.y + (i >> 1)), RM_SHORE);
    }
    *rmTile(ws, p.x, p.y) = RM_MARSH;
    for (int i = 0; i < 5; ++i) {
        W2DPoint at = {(int16_t)(p.x + patch[i][0]), (int16_t)(p.y + patch[i][1])};
        w2d_rmGrowMarsh(ws, seed, at);
    }
}
