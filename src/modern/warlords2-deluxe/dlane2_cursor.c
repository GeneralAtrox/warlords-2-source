#include "dlane2.h"
#include <string.h>

static int16_t value(const uint8_t *p)
{
    int16_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

static int special(int tile)
{
    return tile == 1 || tile == 2 || tile == 3 || tile == 10;
}

static int16_t tileShape(int tile)
{
    if (tile == 10)
        return 4;
    return tile == 11 ? 8 : 5;
}

int16_t w2d_mapPointerShape(int16_t x, int16_t y, uint8_t over, const uint8_t *controllers, const uint8_t *side, const uint8_t *options, const uint8_t *players, const uint8_t *terrain, const uint8_t *relations, const uint8_t *map, const uint8_t *roads, const uint8_t *cost, const uint8_t *keys, const uint8_t *playing, const uint8_t *mode, const uint8_t *army)
{
    int current = value(side), pos = 112 * y + x;
    int tile, owner, occupied, source = 7, distance = 0;
    int path, travel, allowed;
    if (value(controllers + 2 * current))
        return 1;
    if (!*playing) {
        int16_t local = 0, i;
        if (!over)
            return 2;
        for (i = 0; i < 8; ++i) {
            if (players[20 * i] == W2D_CALL(w2d_l2_myNumber)()) {
                local = i;
                break;
            }
        }
        if (!W2D_CALL(w2d_l2_visible)(local, x, y))
            return 5;
        return tileShape(terrain[map[2 * pos]]);
    }
    if (!over)
        return (*keys & 8) ? 12 : 2;
    tile = terrain[map[2 * pos]];
    owner = map[2 * pos + 1] & 15;
    occupied = map[2 * pos + 1] & 16;
    if (army) {
        int16_t ax = value(army), ay = value(army + 2);
        distance = W2D_CALL(w2d_l2_distance)(x, y, ax, ay);
        source = terrain[map[2 * (112 * ay + ax)]];
    }
    allowed = W2D_CALL(w2d_l2_accessible)(1, x, y);
    travel = value(mode);
    path = !army || travel == 2 ? 1 : value(cost + 2 * tile);
    if (value(cost + 2 * tile) == 7)
        path = 0;
    if (roads[pos] & 31)
        path = 1;
    if (!allowed || path < 1)
        return 5;
    if (*keys & 3) {
        if (army && distance < 2 && current != owner &&
            (tile == 10 || occupied) && value(options + 16))
            return 10;
        return tileShape(tile);
    }
    if (occupied && current == owner && !(*keys & 4)) {
        if (*keys & 8)
            return 12;
        if (!army || distance < 1)
            return 6;
        return travel != 2 && (tile == 2 || tile == 3) ? 3 : 7;
    }
    if (army && distance < 2 && current != owner && (tile == 10 || occupied)) {
        int aboard = value(army + 12) & 0x1000;
        int blocked = travel == 1 && (aboard ? source == 3 && !special(tile)
                                             : tile == 3 && !special(source));
        if (!blocked) {
            if (value(options) && owner != 15) {
                int relation = relations[8 * current + owner] & 3;
                if (tile == 10 ? relation != 2 : relation == 0)
                    return 11;
            }
            return 9;
        }
    }
    if (army && (current == owner || (owner == 15 && tile != 10))) {
        if (*keys & 8)
            return 12;
        if (distance > 0 && (*keys & 4) && occupied)
            return 6;
        return travel != 2 && (tile == 2 || tile == 3) ? 3 : 7;
    }
    return tileShape(tile);
}
