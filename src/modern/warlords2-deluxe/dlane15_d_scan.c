#include "dlane15_d.h"

static int on_map(int16_t x, int16_t y)
{
    return x >= 0 && y >= 0 && x < L15D_WIDTH && y < L15D_HEIGHT;
}

static int16_t flag_word(const uint8_t *block)
{
    return l15d_rd16(block, 0);
}

/* 2.2.4 6fc5:1a29. Scans the 10 x 10 squares around a search army for the best unseen square to explore: enemy
   cities and sites on the way are offered to 6fc5:1eca and 6fc5:1fc9 (which fill kind, nx and ny). A square
   scores 1d10 + 2 x its distance from the army + its distance from the army's home city + 10 per unseen square
   around it, with a bonus for open land and roads, or for water when the army sails (on a boat, or by a 1 in 4
   chance from a port city). Warlords III 0.10b Aisearch.cpp:286 scanSearchMap (the #if 0 body).
   bonus is ds:0x7fe4 (the group's movement bonus), status ds:0x7fe6 (2 when the group flies), costs ds:0x123a. */
int16_t w2d_scanSearchMapBlocks(int16_t army, uint8_t *x, uint8_t *y, uint8_t *kind, uint8_t *nx, uint8_t *ny,
                                const uint8_t *state, uint8_t *map, const uint8_t *roads, const uint8_t *costs,
                                const uint8_t *bonus, const uint8_t *status)
{
    const uint8_t *a = l15d_army(map, army);
    int16_t found = 0, best = 0;
    int16_t from_x = l15d_rd16(a, L15D_X), from_y = l15d_rd16(a, L15D_Y);
    int16_t home = (int8_t)a[L15D_HOME];
    int16_t home_x = l15d_cityX(state, home), home_y = l15d_cityY(state, home);
    int naval = (l15d_rd16(a, L15D_FLAGS) & 0x1000) != 0;
    l15d_wr16(kind, 0, 0);
    if (!W2D_CALL(w2d_l15d_dice)(1, 4, -1) && l15d_class(state, map, from_x, from_y) == 10 &&
        W2D_CALL(w2d_l15d_inPort)(from_x, from_y) && a[L15D_TYPE] != L15D_HERO)
        naval = 1;
    for (int16_t sx = (int16_t)(from_x - 5); sx < from_x + 5; ++sx) {
        for (int16_t sy = (int16_t)(from_y - 5); sy < from_y + 5; ++sy) {
            if (!on_map(sx, sy))
                continue;
            if (l15d_class(state, map, sx, sy) == 10 &&
                (map[l15d_tile(sx, sy) + 1] & 15) != l15d_rd16(state, L15D_SIDE))
                W2D_CALL(w2d_l15d_testCity)(army, sx, sy, kind, nx, ny);
            if (l15d_class(state, map, sx, sy) == 11)
                W2D_CALL(w2d_l15d_testSite)(army, sx, sy, kind, nx, ny);
            int16_t terrain = (int8_t)l15d_class(state, map, sx, sy);
            if (terrain == 10)
                continue;
            int road = l15d_road(roads, sx, sy) & 0x1f;
            if (flag_word(status) != 2 && !road && !(flag_word(bonus) & 1) && terrain == 5)
                continue;
            if ((l15d_road(roads, sx, sy) >> 5) & 1)
                continue;
            if (!road && l15d_rd16(costs, (uint32_t)(2 * terrain)) == 7)
                continue;
            if (flag_word(status) != 2 && !l15d_rd16(costs, (uint32_t)(2 * terrain)))
                continue;
            int16_t hidden = 0;
            for (int16_t hx = (int16_t)(sx - 1); hx <= sx + 1; ++hx) {
                for (int16_t hy = (int16_t)(sy - 1); hy <= sy + 1; ++hy) {
                    if (on_map(hx, hy) && !((l15d_road(roads, hx, hy) >> 5) & 1))
                        ++hidden;
                }
            }
            if (hidden < 2)
                continue;
            int16_t extra = 0;
            if (naval) {
                if (terrain == 2 || terrain == 3)
                    extra = (int16_t)(extra + 200);
            } else if (terrain != 2 && terrain != 3) {
                if (terrain != 5)
                    extra = (int16_t)(extra + 100);
                if (road)
                    extra = (int16_t)(extra + 200);
            }
            int16_t near = W2D_CALL(w2d_l15d_distance)(sx, sy, from_x, from_y);
            int16_t away = W2D_CALL(w2d_l15d_distance)(sx, sy, home_x, home_y);
            int16_t roll = W2D_CALL(w2d_l15d_dice)(1, 10, 0);
            int16_t value = (int16_t)(roll + 2 * near + away + 10 * hidden + extra);
            if (naval && extra)
                value = (int16_t)(value + 10 * (away > 50 ? 50 : away));
            if (best < value) {
                best = value;
                l15d_wr16(x, 0, sx);
                l15d_wr16(y, 0, sy);
                found = 1;
            }
        }
    }
    return found;
}

/* 2.2.4 6fc5:1eca. An enemy city square near a search army (under 4 squares, or any when the group flies; a
   boat only from a port): when a square around it has been seen, kind becomes 1 and nx, ny the city square. */
void w2d_scanTestCityBlocks(int16_t army, int16_t x, int16_t y, uint8_t *kind, uint8_t *nx, uint8_t *ny,
                            uint8_t *map, const uint8_t *roads, const uint8_t *status)
{
    const uint8_t *a = l15d_army(map, army);
    int16_t distance = flag_word(status) == 2 ? 2
        : W2D_CALL(w2d_l15d_distance)(l15d_rd16(a, L15D_X), l15d_rd16(a, L15D_Y), x, y);
    int boat = (l15d_rd16(a, L15D_FLAGS) & 0x1000) != 0;
    if (distance >= 4 || (boat && !W2D_CALL(w2d_l15d_inPort)(x, y)))
        return;
    for (int16_t sx = (int16_t)(x - 1); sx <= x + 1; ++sx) {
        for (int16_t sy = (int16_t)(y - 1); sy <= y + 1; ++sy) {
            if (on_map(sx, sy) && ((l15d_road(roads, sx, sy) >> 5) & 1)) {
                l15d_wr16(kind, 0, 1);
                l15d_wr16(nx, 0, x);
                l15d_wr16(ny, 0, y);
            }
        }
    }
}

/* 2.2.4 6fc5:1fc9. A site square near a search army not on a boat, when nothing was found yet: when a square
   around it has been seen, kind becomes 2 and nx, ny the site square. */
void w2d_scanTestSiteBlocks(int16_t army, int16_t x, int16_t y, uint8_t *kind, uint8_t *nx, uint8_t *ny,
                            uint8_t *map, const uint8_t *roads)
{
    int boat = (l15d_rd16(l15d_army(map, army), L15D_FLAGS) & 0x1000) != 0;
    if (l15d_rd16(kind, 0) || boat)
        return;
    for (int16_t sx = (int16_t)(x - 1); sx <= x + 1; ++sx) {
        for (int16_t sy = (int16_t)(y - 1); sy <= y + 1; ++sy) {
            if (on_map(sx, sy) && ((l15d_road(roads, sx, sy) >> 5) & 1)) {
                l15d_wr16(kind, 0, 2);
                l15d_wr16(nx, 0, x);
                l15d_wr16(ny, 0, y);
            }
        }
    }
}
