#include "dlane15_e.h"

#include <string.h>

enum { TERRAIN_CLASSES = 0x710, MAP_WIDTH = 112, MAP_HEIGHT = 156, FRAME_COSTS = 0x54f8, FRAME_COLUMN = 0x138,
       BUSY = 0x1000, CITY_CLASS = 10, WATER_CLASS = 2, BRIDGE_CLASS = 3, ROAD = 0x20, ARMY_HERE = 0x10 };

static int16_t magnitude(int16_t value)
{
    return (int16_t)(value < 0 ? -value : value);
}

/* Whether the square holds a stack of the rival the group can reach this turn on open land beside a road. */
static int reachable_enemy(int16_t x, int16_t y, int16_t rival, const uint8_t *state, const uint8_t *tiles,
                           const uint8_t *roads, const uint8_t *frame, const uint8_t *points)
{
    const uint8_t *tile = tiles + (uint16_t)(y * 0xe0 + x * 2);
    int16_t terrain;

    if (!(tile[1] & ARMY_HERE) || (tile[1] & 0xf) != rival)
        return 0;
    terrain = (int8_t)state[TERRAIN_CLASSES + tile[0]];
    if (terrain == CITY_CLASS || terrain == BRIDGE_CLASS || terrain == WATER_CLASS)
        return 0;
    if (magnitude(l15e_rd16(frame, (uint32_t)(FRAME_COSTS + x * FRAME_COLUMN + y * 2))) > l15e_rd16(points, 0) - 1)
        return 0;
    return (roads[(uint16_t)(y * MAP_WIDTH + x)] & ROAD) != 0;
}

/* 71cd:0d56. Unless the commander (the first troop) is busy, the group looks within the radius for the rival stack
   with the best odds above 75 that is large and strong or holds a hero, attacks it and keeps its city order (2). */
int16_t w2d_attackNearbyEnemyStackBlocks(uint8_t *troops, int16_t rival, int16_t radius, const uint8_t *state,
                                         const uint8_t *tiles, uint8_t *armies, const uint8_t *roads,
                                         const uint8_t *frame, uint8_t *frame_pointer, const uint8_t *points,
                                         const uint8_t *abort, uint8_t *selected, uint8_t *work)
{
    const uint8_t *lead = armies + L15E_ARMY_SIZE * l15e_rd16(troops, 0);
    int16_t from_x = l15e_rd16(lead, 0), from_y = l15e_rd16(lead, 2);
    int16_t busy = l15e_rd16(lead, 0xc) & BUSY;
    int16_t best_x = -1, best_y = -1, best = 0, order, x, y, i;
    uint32_t locked = W2D_CALL(w2d_l15e_lockMap)();

    l15e_wr16(frame_pointer, 0, (int16_t)(uint16_t)locked);
    l15e_wr16(frame_pointer, 2, (int16_t)(uint16_t)(locked >> 16));
    if (busy)
        return 0;
    for (x = from_x - radius; x < from_x + radius; ++x) {
        for (y = from_y - radius; y < from_y + radius; ++y) {
            int16_t odds, count, strength, heroes;
            if (x < 0 || y < 0 || x >= MAP_WIDTH || y >= MAP_HEIGHT ||
                !reachable_enemy(x, y, rival, state, tiles, roads, frame, points))
                continue;
            W2D_CALL(w2d_l15e_stackAt)(x, y, work, work + 2, work + 4);
            odds = W2D_CALL(w2d_l15e_predict)(x, y);
            count = l15e_rd16(work, 0);
            strength = l15e_rd16(work, 2);
            heroes = l15e_rd16(work, 4);
            memset(work, 0, 6);
            if (odds > 75 && ((count > 2 && strength > 10) || heroes != 0) && odds > best) {
                best_x = x;
                best_y = y;
                best = odds;
            }
        }
    }
    if (best_x == -1)
        return 0;
    order = (lead[0xe] & 0xf) == 1 ? (lead[0xf] >> 1) & 0x7f : -1;
    W2D_CALL(w2d_l15e_assault)(troops, 4, 0, 0x20);
    l15e_wr16(selected, 0x12, best_x);
    l15e_wr16(selected, 0x14, best_y);
    W2D_CALL(w2d_l15e_updateArmy)(selected);
    W2D_CALL(w2d_l15e_poll)();
    W2D_CALL(w2d_l15e_moveSelected)(best_x, best_y, 0);
    if (abort[0])
        return 0;
    for (i = 0; i < 8; ++i) {
        int16_t id = l15e_rd16(troops, 2 * i);
        uint8_t *army;
        if (id == -1)
            continue;
        army = armies + L15E_ARMY_SIZE * id;
        if ((int8_t)army[5] != l15e_rd16(state, L15E_SIDE)) {
            l15e_wr16(troops, 2 * i, -1);
            continue;
        }
        if (order == -1)
            continue;
        army[0xe] = (uint8_t)((army[0xe] & 0xf0) | 1);
        army[0xf] = (uint8_t)((army[0xf] & 1) | (order & 0x7f) << 1);
        W2D_CALL(w2d_l15e_updateArmy)(army);
    }
    return 2;
}
