#include "random_map.h"
#include "pilot_far.h"
#include "pilot_j.h"
#include "pilot_u.h"
#include "pilot_v.h"
#include "pilot_w.h"

/* 4e47:0000. DI survives the intervening calls. 4e47:03d9 passes
   that saved value as the adjustment of its first diagonal roll. */
void w2c_createForest(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, int16_t di)
{
    w2c_mapWorkspaceSetLandTarget(ws);
    while (!w2c_mapWorkspaceCountReached(ws)) {
        w2c_randomMapGrowTileFourPatch(r, ws, on, flags);
        w2c_fillTerrainFourGaps(r, di, ws, on, flags);
    }
}

/* 4fc9:010a. Only plain candidates count towards the four attempts.
   DOS uses five-cell margins and looks for shore (3), not open water. */
void w2c_newMarsh(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    int16_t x, y;
    int tries = 0;
    for (;;) {
        x = w2c_dice(r, 1, 102, 5);
        y = w2c_dice(r, 1, 146, 5);
        if (ws[RM_TILES + y * RM_WIDTH + x] != RM_PLAIN) continue;
        if (tries >= 4) break;
        int16_t xp = (int16_t)(x + 1), yp = (int16_t)(y + 1);
        int found = w2c_terrainNear(x, y, RM_SHORE, ws);
        found |= w2c_terrainNear(xp, y, RM_SHORE, ws);
        found |= w2c_terrainNear(x, yp, RM_SHORE, ws);
        found |= w2c_terrainNear(xp, yp, RM_SHORE, ws);
        ++tries;
        if (found) break;
    }
    ws[RM_TILES + y * RM_WIDTH + x] = RM_MARSH;
    w2c_drawMiniMapCell(x, y, on, flags, ws);
    static const int8_t delta[5][2] = {{0,0}, {1,1}, {-1,-1}, {-1,1}, {1,-1}};
    for (int i = 0; i < 5; ++i)
        w2c_scatterTerrainAroundPoint(r, (int16_t)(x + delta[i][0]), (int16_t)(y + delta[i][1]),
                                      on, flags, ws);
}

void w2c_createMarsh(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags)
{
    int16_t count = w2c_dice(r, 1, 3, 0);
    for (int i = 0; i < count; ++i) w2c_newMarsh(r, ws, on, flags);
}
