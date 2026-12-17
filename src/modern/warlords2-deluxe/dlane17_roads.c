#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"
#include "deluxe.h"

int16_t w2d_rmRunRoad(uint32_t table, int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t stop,
    uint8_t *flags, uint8_t *ws, const uint8_t *path, uint8_t *request)
{
    int16_t ok;
    rmPutWord(request, x);
    rmPutWord(request + 2, y);
    rmPutWord(request + 4, tx);
    rmPutWord(request + 6, ty);
    rmPutWord(request + 8, 0);
    rmPutWord(request + 10, 1);
    ok = W2D_CALL(w2d_l17_testMove)(request);
    memset(request, 0, 12);
    if (!ok) return 0;
    W2D_CALL(w2d_l17_relock)();
    for (int i = 0; i < 200; ++i) {
        int tile, pos;
        if ((x == tx && y == ty) || path[i] == 0xff || !w2d_lordsCurmv0(&x, &y, path[i]))
            break;
        pos = y * RM_WIDTH + x;
        if ((flags[pos] & 31) && stop)
            break;
        tile = *rmTile(ws, x, y);
        if (tile != RM_SHORE && tile != RM_WATER && tile != RM_INSIDE)
            flags[pos] = (uint8_t)((flags[pos] & 0xe0) | 1);
        if (i % 6 == 5)
            W2D_CALL(w2d_l17_markNear)(table, x, y);
    }
    return 1;
}

void w2d_rmCreateRoads(uint8_t *flags, uint8_t *ws, uint8_t *tiles, uint32_t *link,
    uint8_t *table, uint8_t *pair, uint32_t *seed)
{
    int16_t phase = 4;
    *link = W2D_CALL(w2d_l17_allocateRoads)(700);
    W2D_CALL(w2d_l17_progress)(81);
    W2D_CALL(w2d_l17_initRoads)();
    for (int i = 0; i < RM_WIDTH * RM_HEIGHT; ++i) {
        tiles[2 * i + 1] &= 0x7f;
        flags[i] &= 0xe0;
    }
    W2D_CALL(w2d_l17_progress)(82);
    W2D_CALL(w2d_l17_crossings)(*link);
    memset(table + 600, 0, 100);
    W2D_CALL(w2d_l17_progress)(83);
    while (W2D_CALL(w2d_l17_pickPair)(*link, pair, pair + 2)) {
        if (phase < 10 && !w2d_scenarioDice(seed, 1, 3, -1)) {
            W2D_CALL(w2d_l17_progress)((int16_t)(80 + phase));
            ++phase;
        }
        W2D_CALL(w2d_l17_setTerrain)(14, 1);
        W2D_CALL(w2d_l17_relock)();
        W2D_CALL(w2d_l17_connect)(*link, rmWord(pair), rmWord(pair + 2));
    }
    memset(pair, 0, 4);
    W2D_CALL(w2d_l17_releaseRoads)(*link);
    *link = 0;
    W2D_CALL(w2d_l17_relock)();
    for (int i = 0; i < RM_WIDTH * RM_HEIGHT; ++i) {
        int tile = ws[RM_TILES + i];
        if (tile == RM_SITE || tile == RM_CITY)
            flags[i] &= 0xe0;
    }
}
