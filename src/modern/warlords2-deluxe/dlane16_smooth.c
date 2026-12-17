/* Choosing the map pictures of a random world (W2.EXE 2.2.4, 951c). */
#include "dlane16_world.h"

enum { ALONE = 13 };  /* the shape used for a lone forest or hill square */

/* 951c:0000 */
void w2d_rmSmooth(uint8_t *ws, uint8_t *map, const uint8_t *state, uint32_t *seed)
{
    w2d_rmFirstPictures(ws, map, state);
    w2d_rmSmoothTerrain(ws, map, seed);
    w2d_rmSmoothTerrain(ws, map, seed);
}

/* 951c:00fc. A city is four pictures from its top left square. One on the last row writes
   226 bytes past the map, as in DOS; the city passes never place one there. */
void w2d_rmFirstPictures(uint8_t *ws, uint8_t *map, const uint8_t *state)
{
    for (int y = 0; y < RM_HEIGHT; ++y)
        for (int x = 0; x < RM_WIDTH; ++x) {
            int8_t tile = (int8_t)*rmTile(ws, x, y);
            uint8_t *at = rmPicture(map, x, y);
            if (tile == RM_SITE) *at = ws[RM_SITE_PICTURE + rmVersion(x, y)];
            else if (tile != RM_CITY) *at = ws[(uint16_t)(RM_TILE_SETS + tile * 64 + rmVersion(x, y))];
            else if (x > 0 && y > 0 && *rmTile(ws, x, y - 1) != RM_CITY && *rmTile(ws, x - 1, y) != RM_CITY) {
                uint8_t first = ws[RM_CITY_PICTURE];
                at[0] = first;
                at[2] = (uint8_t)(first + 1);
                at[RM_MAP_ROW] = (uint8_t)(first + 16);
                at[RM_MAP_ROW + 2] = (uint8_t)(first + 17);
            }
        }
    for (int side = 0; side < 8; ++side) {
        const uint8_t *capital = state + STATE_SIDES + 2 + side * STATE_SIDE_BYTES;
        *rmPicture(map, rmWord(capital), rmWord(capital + 2)) = ws[RM_CAPITAL_PICTURE];
    }
}

void rmLay(uint8_t *ws, uint8_t *map, int x, int y, uint8_t tile, int shape)
{
    *rmTile(ws, x, y) = tile;
    *rmPicture(map, x, y) = ws[RM_TILE_SETS + tile * 64 + shape * 4 + rmVersion(x, y)];
}

static int shapeFor(const uint8_t *ws, int16_t around)
{
    return (int8_t)ws[RM_SHAPES + around];
}

static void smoothWater(uint8_t *ws, uint8_t *map, uint32_t *seed, int16_t x, int16_t y)
{
    int shape = shapeFor(ws, w2d_rmWaterAround(ws, x, y));
    W2DPoint at = {x, y};
    if (shape >= 0) {
        rmLay(ws, map, x, y, RM_WATER, shape);
        return;
    }
    rmLay(ws, map, x, y, RM_MARSH, 0);
    w2d_rmGrowMarsh(ws, seed, at);
    rmPicture(map, x, y)[1] &= 0x7f;
}

/* A lone square becomes plain half the time and otherwise keeps its tile. */
static void smoothPatch(uint8_t *ws, uint8_t *map, uint32_t *seed, int x, int y, uint8_t tile, int shape)
{
    if (shape >= 0) rmLay(ws, map, x, y, tile, shape);
    else if (w2d_scenarioDice(seed, 1, 10, 0) > 5) rmLay(ws, map, x, y, tile, ALONE);
    else rmLay(ws, map, x, y, RM_PLAIN, 0);
}

static void smoothMountain(uint8_t *ws, uint8_t *map, int hills, int16_t x, int16_t y)
{
    int shape = shapeFor(ws, w2d_rmMountainsAround(ws, x, y));
    if (shape >= 0) rmLay(ws, map, x, y, RM_MOUNTAIN, shape);
    else rmLay(ws, map, x, y, hills ? RM_HILL : RM_PLAIN, 0);
}

/* 951c:0675. Water first, then forest, mountains, hills and marsh, each over the whole map. */
void w2d_rmSmoothTerrain(uint8_t *ws, uint8_t *map, uint32_t *seed)
{
    static const uint8_t passes[5] = {RM_WATER, RM_FOREST, RM_MOUNTAIN, RM_HILL, RM_MARSH};
    int hills = W2D_CALL(w2d_l16_terrainHasHills)();
    for (int pass = 0; pass < 5; ++pass)
        for (int16_t y = 0; y < RM_HEIGHT; ++y)
            for (int16_t x = 0; x < RM_WIDTH; ++x) {
                uint8_t tile = *rmTile(ws, x, y);
                if (tile != passes[pass] && !(pass == 0 && tile == RM_SHORE)) continue;
                if (pass == 0) smoothWater(ws, map, seed, x, y);
                else if (pass == 1) smoothPatch(ws, map, seed, x, y, tile, shapeFor(ws, w2d_rmForestAround(ws, x, y)));
                else if (pass == 2) smoothMountain(ws, map, hills, x, y);
                else if (pass == 3) smoothPatch(ws, map, seed, x, y, tile, shapeFor(ws, w2d_rmHillsAround(ws, x, y)));
                else if (w2d_scenarioDice(seed, 1, 10, 0) <= 6) rmLay(ws, map, x, y, tile, 0);
                else *rmPicture(map, x, y) = ws[RM_TILE_SETS + RM_MARSH * 64 + 4 * w2d_scenarioDice(seed, 1, 4, 0)];
            }
}

/* A bit for each neighbour that is one of the tiles or off the map. */
static int16_t around(uint8_t *ws, int x, int y, uint8_t a, uint8_t b, uint8_t c)
{
    int bits = 0;
    for (int i = 0; i < 8; ++i) {
        W2DPoint step = rmStep(ws, i);
        int16_t nx = (int16_t)(x + step.x), ny = (int16_t)(y + step.y);
        uint8_t tile = *rmTile(ws, nx, ny);
        if (nx < 0 || ny < 0 || nx >= RM_WIDTH || ny >= RM_HEIGHT || tile == a || tile == b || tile == c) bits |= 1 << i;
    }
    return (int16_t)bits;
}

/* 951c:0e87 */
int16_t w2d_rmWaterAround(uint8_t *ws, int16_t x, int16_t y)
{
    return around(ws, x, y, RM_WATER, RM_SHORE, RM_INSIDE);
}

/* 951c:0f4d */
int16_t w2d_rmForestAround(uint8_t *ws, int16_t x, int16_t y)
{
    return around(ws, x, y, RM_FOREST, RM_FOREST, RM_FOREST);
}

/* 951c:0fe3 */
int16_t w2d_rmMountainsAround(uint8_t *ws, int16_t x, int16_t y)
{
    return around(ws, x, y, RM_MOUNTAIN, RM_MOUNTAIN, RM_MOUNTAIN);
}

/* 951c:1079 */
int16_t w2d_rmHillsAround(uint8_t *ws, int16_t x, int16_t y)
{
    return around(ws, x, y, RM_MOUNTAIN, RM_HILL, RM_HILL);
}

/* 951c:11d3. Whether the water square has one of the four straight shore pictures. */
uint8_t w2d_rmStraightShore(uint8_t *ws, int16_t x, int16_t y)
{
    int shape = shapeFor(ws, w2d_rmWaterAround(ws, x, y));
    int16_t picture = rmWord(ws + RM_TILE_SETS + RM_WATER * 64 + shape * 4);
    return picture == 0x24 || picture == 0x20 || picture == 0x26 || picture == 0x28;
}
