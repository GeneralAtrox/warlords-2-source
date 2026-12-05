#include "pilot_w.h"
#include "pilot_b.h"
#include "pilot_i.h"
#include "pilot_p.h"

static int16_t wordAt(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void putWord(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)((uint16_t)value >> 8);
}

/* The terrain byte of cell (x, y) in the workspace: 0x70 cells a row from +0x6120, 16-bit offsets. */
static uint8_t *cell(uint8_t *workspace, int16_t x, int16_t y)
{
    return workspace + (uint16_t)(y * 0x70 + x + 0x6120);
}

static void redraw(uint8_t *workspace, const uint8_t *miniMapOn, const uint8_t *terrain, int16_t x, int16_t y)
{
    w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
}

/* Steps (x, y) by the direction pair `dir` (words at +0xbc, stride 4), clamps it to the map, and when the
   cell there is tile 7 turns it into tile 4, redraws it and counts it in the word at +0x1f52. */
static void stepAndFill(uint8_t *ws, const uint8_t *on, const uint8_t *terrain, int16_t dir, int16_t *x,
                        int16_t *y)
{
    *x = (int16_t)(*x + wordAt(ws, (uint16_t)(0xbc + dir * 4)));
    *y = (int16_t)(*y + wordAt(ws, (uint16_t)(0xbe + dir * 4)));
    w2c_clampMapPoint(x, y);
    if (*cell(ws, *x, *y) == 7) {
        *cell(ws, *x, *y) = 4;
        redraw(ws, on, terrain, *x, *y);
        putWord(ws, 0x1f52, (int16_t)(wordAt(ws, 0x1f52) + 1));
    }
}

/* 1.02 4e47:00b5 (FUN_4e47_00b5): grows one patch of tile 4 over tile 7 on the random map. It rolls random
   cells until one holds 7, then 8 arm lengths: 65% of the time dice(1,8,2) each with the branch scale (4, 2),
   else dice(1,10,5) with (6, 4). That cell becomes 4, and each arm walks along its direction (clamped to the
   map) turning tile 7 into 4; after each step two side branches, along directions +2 and +6, walk dice(1,
   scale - n/2, bias - n/4) and dice(1, scale - n/2, bias - n/3) cells, where n counts the arm's steps. Each
   changed cell is redrawn on the mini-map and counted in the workspace word at +0x1f52. */
void w2c_randomMapGrowTileFourPatch(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *terrain)
{
    int16_t arms[8], scale, bias, x, y;
    do {
        x = w2c_dice(r, 1, 0x70, -1);
        y = w2c_dice(r, 1, 0x9c, -1);
    } while (*cell(ws, x, y) != 7);
    if (w2c_dice(r, 1, 100, 0) < 0x41) {
        for (int16_t i = 0; i < 8; ++i)
            arms[i] = w2c_dice(r, 1, 8, 2);
        scale = 4;
        bias = 2;
    } else {
        for (int16_t i = 0; i < 8; ++i)
            arms[i] = w2c_dice(r, 1, 10, 5);
        scale = 6;
        bias = 4;
    }
    *cell(ws, x, y) = 4;
    redraw(ws, on, terrain, x, y);
    putWord(ws, 0x1f52, (int16_t)(wordAt(ws, 0x1f52) + 1));
    for (int16_t dir = 0; dir < 8; ++dir) {
        int16_t cx = x, cy = y, n = 0;
        for (int16_t step = 0; arms[dir] > step; ++step) {
            int16_t left = (int16_t)((dir + 2) % 8), right = (int16_t)((dir + 6) % 8);
            int16_t lengthLeft, lengthRight, ex, ey;
            stepAndFill(ws, on, terrain, dir, &cx, &cy);
            ++n;
            lengthLeft = w2c_dice(r, 1, (int16_t)(scale - n / 2), (int16_t)(bias - n / 4));
            lengthRight = w2c_dice(r, 1, (int16_t)(scale - n / 2), (int16_t)(bias - n / 3));
            ex = cx;
            ey = cy;
            for (int16_t i = 0; i < lengthLeft; ++i)
                stepAndFill(ws, on, terrain, left, &ex, &ey);
            ex = cx;
            ey = cy;
            for (int16_t i = 0; i < lengthRight; ++i)
                stepAndFill(ws, on, terrain, right, &ex, &ey);
        }
    }
}

static int allFour(uint8_t *ws, int16_t x, int16_t y, uint8_t tile)
{
    return *cell(ws, x, (int16_t)(y + 1)) == tile && *cell(ws, (int16_t)(x + 1), y) == tile &&
           *cell(ws, (int16_t)(x - 1), y) == tile && *cell(ws, x, (int16_t)(y - 1)) == tile;
}

/* Sets (x, y) to `tile` and redraws it. */
static void paint(uint8_t *ws, const uint8_t *on, const uint8_t *terrain, int16_t x, int16_t y, uint8_t tile)
{
    *cell(ws, x, y) = tile;
    redraw(ws, on, terrain, x, y);
}

/* 1.02 4d71:002e (random_map_smooth_highlands). Pass one, column by column: an inner tile 7 with tile 6 on all
   four sides becomes 6, or with tile 5 on all four sides becomes 5; any tile 6 with tile 3 among its eight
   neighbours (w2c_terrainNear) becomes 7. Pass two over the inner cells: a tile 6 on one diagonal with
   neither corner of the other diagonal both 6 gets one of the missing corners turned to 6, picked by
   dice(1,10) > 5, to close the diagonal. Every changed cell is redrawn on the mini-map. */
void w2c_randomMapSmoothHighlands(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *terrain)
{
    for (int16_t x = 0; x < 0x70; ++x) {
        for (int16_t y = 0; y < 0x9c; ++y) {
            if (x != 0 && y != 0 && x != 0x6f && y != 0x9b && *cell(ws, x, y) == 7) {
                if (allFour(ws, x, y, 6))
                    paint(ws, on, terrain, x, y, 6);
                if (allFour(ws, x, y, 5))
                    paint(ws, on, terrain, x, y, 5);
            }
            if (*cell(ws, x, y) == 6 && w2c_terrainNear(x, y, 3, ws) != 0)
                paint(ws, on, terrain, x, y, 7);
        }
    }
    for (int16_t x = 1; x < 0x6f; ++x) {
        for (int16_t y = 1; y < 0x9b; ++y) {
            int16_t xm = (int16_t)(x - 1), xp = (int16_t)(x + 1), ym = (int16_t)(y - 1), yp = (int16_t)(y + 1);
            if (*cell(ws, x, y) != 6)
                continue;
            if (*cell(ws, xp, yp) == 6 && *cell(ws, xm, ym) == 6 && *cell(ws, xp, ym) != 6 &&
                *cell(ws, xm, yp) != 6) {
                if (w2c_dice(r, 1, 10, 0) > 5)
                    paint(ws, on, terrain, xm, yp, 6);
                else
                    paint(ws, on, terrain, xp, ym, 6);
            } else if (*cell(ws, xm, yp) == 6 && *cell(ws, xp, ym) == 6 && *cell(ws, xm, ym) != 6 &&
                       *cell(ws, xp, yp) != 6) {
                if (w2c_dice(r, 1, 10, 0) > 5)
                    paint(ws, on, terrain, xp, yp, 6);
                else
                    paint(ws, on, terrain, xm, ym, 6);
            }
        }
    }
}

/* 1.02 4d71:03af (FUN_4d71_03af): the workspace word at +0x36 times, picks a random cell (dice(1,0x70,-1),
   dice(1,0x9c,-1)) until it holds tile 7, turns it into tile 5, appends a record to the 14-byte table at
   +0x5dd6 (x, y, word 1, word 0), counted by the word at +0x611e, and redraws the cell. */
void w2c_randomMapSeedTileFive(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *terrain)
{
    for (int16_t i = 0; wordAt(ws, 0x36) > i; ++i) {
        int16_t x, y, n;
        do {
            x = w2c_dice(r, 1, 0x70, -1);
            y = w2c_dice(r, 1, 0x9c, -1);
        } while (*cell(ws, x, y) != 7);
        *cell(ws, x, y) = 5;
        n = wordAt(ws, 0x611e);
        putWord(ws, (uint16_t)(n * 0xe + 0x5dd6), x);
        putWord(ws, (uint16_t)(n * 0xe + 0x5dd8), y);
        putWord(ws, (uint16_t)(n * 0xe + 0x5dda), 1);
        putWord(ws, (uint16_t)(n * 0xe + 0x5ddc), 0);
        putWord(ws, 0x611e, (int16_t)(wordAt(ws, 0x611e) + 1));
        redraw(ws, on, terrain, x, y);
    }
}

/* 1.02 4f5f:04d6 (FUN_4f5f_04d6): every inner tile 5 with at least three of its four orthogonal neighbours
   holding tile 6 becomes 6 and is redrawn on the mini-map (columns outermost, in place). */
void w2c_randomMapSmoothTileFiveToSix(uint8_t *ws, const uint8_t *on, const uint8_t *terrain)
{
    for (int16_t x = 0; x < 0x70; ++x) {
        for (int16_t y = 0; y < 0x9c; ++y) {
            int16_t sixes;
            if (x == 0 || y == 0 || x == 0x6f || y == 0x9b || *cell(ws, x, y) != 5)
                continue;
            sixes = (*cell(ws, x, (int16_t)(y + 1)) == 6) + (*cell(ws, x, (int16_t)(y - 1)) == 6) +
                    (*cell(ws, (int16_t)(x + 1), y) == 6) + (*cell(ws, (int16_t)(x - 1), y) == 6);
            if (sixes >= 3)
                paint(ws, on, terrain, x, y, 6);
        }
    }
}

/* 1.02 5311:03c3 (FUN_5311_03c3): picks one of 50 candidate sites. sites is the block of 50 x words from +0,
   50 y words at +0x64 (x -1 = unused), 50 marked words at +0x12c, 50 words at +0x190 (distance to the nearest
   city) and 50 at +0x1f4 (distance to the nearest marked site). cityBlock is 3c04:0x157b: the city count word,
   then 65-byte records whose first two words are x and y. When the first word at +0x190 is -1, the city
   distances are computed for every used site (10000 when there are no cities). The marked-site distances are
   then always recomputed for each unmarked used site (10000 when none is marked). Each unmarked used site then
   scores dice(1,15,1) plus 30 minus its city distance (not below 0); the first highest score wins and its
   index is returned, -1 when no site qualifies. */
int16_t w2c_pickFarthestSiteIndex(W2cRandom *r, uint8_t *sites, const uint8_t *cityBlock)
{
    int16_t best = -1, bestIndex = -1;
    if (wordAt(sites, 0x190) == -1) {
        for (int16_t i = 49; i >= 0; --i) {
            int16_t nearest = 0x2710;
            if (wordAt(sites, (uint16_t)(i * 2)) == -1)
                continue;
            uint16_t left = (uint16_t)wordAt(cityBlock, 0);
            while (left != 0) {
                const uint8_t *city;
                int16_t d;
                --left;
                city = cityBlock + (uint16_t)(2 + left * 0x41);
                d = w2c_mapDistance(wordAt(sites, (uint16_t)(i * 2)), wordAt(sites, (uint16_t)(0x64 + i * 2)),
                                    wordAt(city, 0), wordAt(city, 2));
                if (d < nearest)
                    nearest = d;
            }
            putWord(sites, (uint16_t)(0x190 + i * 2), nearest);
        }
    }
    for (int16_t i = 49; i >= 0; --i) {
        int16_t nearest = 0x2710;
        if (wordAt(sites, (uint16_t)(0x12c + i * 2)) != 0 || wordAt(sites, (uint16_t)(i * 2)) == -1)
            continue;
        for (int16_t j = 49; j >= 0; --j) {
            int16_t d;
            if (wordAt(sites, (uint16_t)(0x12c + j * 2)) == 0)
                continue;
            d = w2c_mapDistance(wordAt(sites, (uint16_t)(i * 2)), wordAt(sites, (uint16_t)(0x64 + i * 2)),
                                wordAt(sites, (uint16_t)(j * 2)), wordAt(sites, (uint16_t)(0x64 + j * 2)));
            if (d < nearest)
                nearest = d;
        }
        putWord(sites, (uint16_t)(0x1f4 + i * 2), nearest);
    }
    for (int16_t i = 49; i >= 0; --i) {
        int16_t roll, score;
        int32_t gap;
        if (wordAt(sites, (uint16_t)(0x12c + i * 2)) != 0 || wordAt(sites, (uint16_t)(i * 2)) == -1)
            continue;
        roll = w2c_dice(r, 1, 15, 1);
        gap = 30 - wordAt(sites, (uint16_t)(0x190 + i * 2));
        score = (int16_t)((gap < 0 ? 0 : (int16_t)gap) + roll);
        if (score > best) {
            best = score;
            bestIndex = i;
        }
    }
    return bestIndex;
}
