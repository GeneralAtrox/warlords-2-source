#include "random_map.h"
#include "pilot_e.h"
#include "pilot_j.h"
#include "pilot_k.h"
#include "pilot_m.h"
#include "pilot_u.h"

/* The relocated image at 4fef:005c extends through 027b, including
   the loop over the first eight site records at 0228. */
void w2c_runTerrainAutotilePass(const uint8_t *ws, uint8_t *map, const uint8_t *sites)
{
    for (int y = 0; y < RM_HEIGHT; ++y) {
        for (int x = 0; x < RM_WIDTH; ++x) {
            int i = y * RM_WIDTH + x;
            int parity = 2 * (1 - ((x + y) & 1));
            const uint8_t *p = ws + RM_TILES + i;
            if (*p == 10) {
                if (p[-RM_WIDTH] == 10 || p[-1] == 10 || !x || !y) continue;
                if (x + 1 >= RM_WIDTH || y + 1 >= RM_HEIGHT) continue;
                uint8_t base = ws[0x6e4];
                map[2 * i] = base;
                map[2 * i + 2] = (uint8_t)(base + 1);
                map[2 * (i + RM_WIDTH)] = (uint8_t)(base + 16);
                map[2 * (i + RM_WIDTH) + 2] = (uint8_t)(base + 17);
            } else {
                int table = *p == 11 ? 0x724 : 0x464 + *p * 64;
                map[2 * i] = ws[table + parity];
            }
        }
    }
    for (unsigned i = 0; i < 8; ++i) {
        W2cPoint p = w2c_bridgePoint(sites, 31 * i);
        if ((unsigned)p.x < RM_WIDTH && (unsigned)p.y < RM_HEIGHT)
            map[2 * (p.y * RM_WIDTH + p.x)] = ws[0x728];
    }
}

static int maskIndex(uint8_t *ws, int16_t x, int16_t y, int type)
{
    uint16_t mask;
    switch (type) {
    case RM_WATER: mask = w2c_mapNeighbourTerrainBlockedMask(ws, x, y); break;
    case RM_FOREST: mask = w2c_mapNeighbourBlockedMask(x, y, ws); break;
    case RM_MOUNTAIN: mask = w2c_workspaceNeighbourMaskWaterOrEdge(x, y, ws); break;
    default: mask = w2c_neighbourBlockedMask(x, y, ws); break;
    }
    return (int8_t)ws[0x264 + mask];
}

/* 4fef:0464. Every pass observes all earlier writes. In particular the
   mountain pass can create a hill which is processed later in this call. */
void w2c_doSmoothTerrain(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, uint8_t *map)
{
    static const int order[] = {RM_WATER, RM_FOREST, RM_MOUNTAIN, RM_HILL, RM_MARSH};
    for (int pass = 0; pass < 5; ++pass) {
        int type = order[pass];
        for (int16_t y = 0; y < RM_HEIGHT; ++y) {
            for (int16_t x = 0; x < RM_WIDTH; ++x) {
                int i = y * RM_WIDTH + x;
                uint8_t *tile = ws + RM_TILES + i;
                if (*tile != type && !(type == RM_WATER && *tile == RM_SHORE)) continue;
                int parity = 2 * (1 - ((x + y) & 1));
                if (type == RM_MARSH) {
                    int offset = w2c_dice(r, 1, 10, 0) < 7 ? parity : 4 * w2c_dice(r, 1, 4, 0);
                    map[i * 2] = ws[0x664 + offset];
                    continue;
                }
                int index = maskIndex(ws, x, y, type);
                if (index >= 0) {
                    *tile = (uint8_t)type;
                    map[2 * i] = ws[0x464 + type * 64 + 4 * index + parity];
                } else if (type == RM_WATER) {
                    *tile = RM_MARSH;
                    map[2 * i] = ws[0x664 + parity];
                    w2c_scatterTerrainAroundPoint(r, x, y, on, flags, ws);
                    map[2 * i + 1] &= 0x7f;
                } else if (type == RM_MOUNTAIN) {
                    *tile = RM_HILL;
                    map[2 * i] = ws[0x5a4 + parity];
                } else if (w2c_dice(r, 1, 10, 0) <= 5) {
                    *tile = RM_PLAIN;
                    map[2 * i] = ws[0x624 + parity];
                } else {
                    map[2 * i] = ws[(type == RM_FOREST ? 0x598 : 0x5d8) + parity];
                }
            }
        }
    }
}

void w2c_smoothRandomMapTerrain(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags,
                                uint8_t *map, const uint8_t *sites)
{
    w2c_runTerrainAutotilePass(ws, map, sites);
    w2c_doSmoothTerrain(r, ws, on, flags, map);
    w2c_doSmoothTerrain(r, ws, on, flags, map);
}
