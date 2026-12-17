#include "dlane15_d.h"

#include <string.h>

static uint8_t *selected_army(uint8_t *map, const uint8_t *selected)
{
    return map + (uint16_t)l15d_rd16(selected, 0);
}

static void set_flags(uint8_t *army, uint16_t set, uint16_t keep)
{
    l15d_wr16(army, L15D_FLAGS, (int16_t)((l15d_rd16(army, L15D_FLAGS) & keep) | set));
}

/* 2.2.4 6fc5:17da. Orders a search army to a square and moves the selected group there. When the move ends the
   search (result 1) the army loses its search order; unless the turn was aborted it is then marked moved and its
   order cleared. selected is the far pointer ds:0x804c to the selected army record. */
void w2d_moveSearchArmyToBlocks(int16_t army, int16_t x, int16_t y, uint8_t *map, const uint8_t *selected,
                                const uint8_t *abort)
{
    uint8_t *a = l15d_army(map, army);
    l15d_wr16(a, L15D_ORDER_X, x);
    l15d_wr16(a, L15D_ORDER_Y, y);
    W2D_CALL(w2d_l15d_updateArmy)(a);
    W2D_CALL(w2d_l15d_armyMoved)(a);
    const uint8_t *chosen = selected_army(map, selected);
    if (W2D_CALL(w2d_l15d_moveGroup)(l15d_rd16(chosen, L15D_ORDER_X), l15d_rd16(chosen, L15D_ORDER_Y), 0) == 1) {
        set_flags(a, 0, 0xffdf);
        a[L15D_TASK] &= 0xf0;
        a[L15D_TARGET] &= 1;
    }
    if (*abort)
        return;
    set_flags(a, 0x40, 0xffff);
    l15d_wr16(a, L15D_ORDER_Y, -1);
    l15d_wr16(a, L15D_ORDER_X, -1);
    a[L15D_GROUP] = 0;
    W2D_CALL(w2d_l15d_updateArmy)(a);
}

/* 2.2.4 6fc5:18f1. A flying searcher's fallback: the nearest marked city (plan flag bit 0) by distance plus
   1d10, answered as the square up and left of it. */
int16_t w2d_scanSearchCityBlocks(int16_t army, uint8_t *x, uint8_t *y, const uint8_t *state, uint8_t *map,
                                 const uint8_t *plan)
{
    const uint8_t *a = l15d_army(map, army);
    int16_t from_x = l15d_rd16(a, L15D_X), from_y = l15d_rd16(a, L15D_Y), best = 10000, found = -1;
    for (uint16_t city = (uint16_t)l15d_rd16(state, L15D_CITY_COUNT); city-- != 0;) {
        int16_t cx = l15d_cityX(state, (int16_t)city), cy = l15d_cityY(state, (int16_t)city);
        if (l15d_class(state, map, cx, cy) != 10 || !(plan[L15D_CITY_FLAGS + city] & 1))
            continue;
        int16_t distance = W2D_CALL(w2d_l15d_distance)(cx, cy, from_x, from_y);
        distance = (int16_t)(distance + W2D_CALL(w2d_l15d_dice)(1, 10, 0));
        if (distance < best) {
            best = distance;
            found = (int16_t)city;
        }
    }
    if (found == -1)
        return 0;
    l15d_wr16(x, 0, (int16_t)(l15d_cityX(state, found) - 1));
    l15d_wr16(y, 0, (int16_t)(l15d_cityY(state, found) - 1));
    return 1;
}

/* 2.2.4 6fc5:1233. A search army next to an enemy city (within 2 squares of the square it found) that is under
   threat and not marked out of reach attacks it when the predicted odds reach 75 for a hero or a strong army,
   50 while the side holds few targets, else 40 or 75 by the turn. Returns 0 when it does not attack, else 1
   unless the turn was aborted. work holds the order list the original keeps on its stack. */
int16_t w2d_neutralOkBlocks(int16_t army, int16_t x, int16_t y, const uint8_t *state, uint8_t *map,
                            const uint8_t *plan, const uint8_t *selected, const uint8_t *abort, uint8_t *work)
{
    int16_t target = -1, side = l15d_rd16(state, L15D_SIDE);
    for (uint16_t city = (uint16_t)l15d_rd16(state, L15D_CITY_COUNT); city-- != 0;) {
        int16_t cx = l15d_cityX(state, (int16_t)city), cy = l15d_cityY(state, (int16_t)city);
        if (l15d_class(state, map, cx, cy) != 10 || (int8_t)l15d_cityOwner(state, (int16_t)city) == side ||
            l15d_rd16(plan, L15D_EXCLUDED) == (int16_t)city)
            continue;
        if (W2D_CALL(w2d_l15d_distance)(cx, cy, x, y) > 2 || !W2D_CALL(w2d_l15d_cityThreat)((int16_t)city))
            continue;
        if (plan[L15D_CITY_FLAGS + city] & 1)
            W2D_CALL(w2d_l15d_refreshCity)((int16_t)city);
        if (plan[L15D_CITY_FLAGS + city] & 1)
            continue;
        target = (int16_t)city;
        break;
    }
    if (target == -1)
        return 0;
    l15d_list(work, army);
    W2D_CALL(w2d_l15d_orderGroup)(work, 4, 0, 0x20);
    memset(work, 0, 16);
    int16_t odds = W2D_CALL(w2d_l15d_cityOdds)(l15d_cityX(state, target), l15d_cityY(state, target));
    uint8_t *a = l15d_army(map, army);
    int16_t need;
    if (a[L15D_TYPE] == L15D_HERO || (int8_t)a[L15D_STRENGTH] > 3)
        need = 75;
    else if (l15d_rd16(plan, L15D_TARGETS) < (int16_t)(l15d_rd16(state, L15D_CITY_COUNT) / 10))
        need = 50;
    else {
        int16_t turn = (int16_t)(W2D_CALL(w2d_l15d_turn)() / 2);
        if (turn > 10)
            turn = 10;
        else
            turn = (int16_t)(W2D_CALL(w2d_l15d_turn)() / 2);
        need = turn < l15d_rd16(plan, L15D_CITIES_HELD) ? 75 : 40;
    }
    if (odds < need)
        return 0;
    l15d_list(work, army);
    set_flags(a, 0, 0xffdf);
    W2D_CALL(w2d_l15d_updateArmy)(a);
    W2D_CALL(w2d_l15d_orderGroup)(work, 1, target, 0x80);
    memset(work, 0, 16);
    const uint8_t *chosen = selected_army(map, selected);
    W2D_CALL(w2d_l15d_moveGroup)(l15d_rd16(chosen, L15D_ORDER_X), l15d_rd16(chosen, L15D_ORDER_Y), 0);
    return (int16_t)!*abort;
}

/* 2.2.4 6fc5:14c8. A searcher at a site square: a hero (or any army at a kind-1 site it has not visited, unless it
   is on a boat) at a site that is unowned or the side's own moves there; arriving, it searches (heroes through
   6ac8:17e0, others through a979:0000) and at a kind-5 site marks the side's other idle armies of the
   site-taking types on the square as searchers. selected is the far pointer ds:0x804c. */
int16_t w2d_specialOkBlocks(int16_t army, int16_t x, int16_t y, const uint8_t *state, uint8_t *map,
                            const uint8_t *types, uint8_t *selected, const uint8_t *abort, uint8_t *work)
{
    int16_t kind = 0;
    int16_t site = W2D_CALL(w2d_l15d_siteAt)(x, y, &kind);
    uint8_t *a = l15d_army(map, army);
    if (site == -1 || (l15d_rd16(a, L15D_FLAGS) & 0x1000))
        return 0;
    if (kind == 1 && (l15d_rd16(a, L15D_FLAGS) & W2D_CALL(w2d_l15d_siteMask)(site)))
        return 0;
    if (a[L15D_TYPE] != L15D_HERO && kind != 1)
        return 0;
    int16_t owner = map[l15d_tile(x, y) + 1] & 15;
    if (owner != 15 && l15d_rd16(state, L15D_SIDE) != owner)
        return 0;
    l15d_list(work, army);
    W2D_CALL(w2d_l15d_orderGroup)(work, 4, 0, 0);
    memset(work, 0, 16);
    uint8_t *chosen = selected_army(map, selected);
    l15d_wr16(chosen, L15D_ORDER_X, x);
    l15d_wr16(chosen, L15D_ORDER_Y, y);
    W2D_CALL(w2d_l15d_updateArmy)(chosen);
    chosen = selected_army(map, selected);
    if (W2D_CALL(w2d_l15d_moveGroup)(l15d_rd16(chosen, L15D_ORDER_X), l15d_rd16(chosen, L15D_ORDER_Y), 0) == 1 ||
        *abort)
        return 0;
    if (l15d_rd16(a, L15D_X) != x || l15d_rd16(a, L15D_Y) != y) {
        if (kind == 1 && (l15d_rd16(a, L15D_FLAGS) & 0x1000))
            set_flags(a, (uint16_t)W2D_CALL(w2d_l15d_siteMask)(site), 0xffff);
        set_flags(a, 0x40, 0xffff);
    } else {
        l15d_wr16(selected, 0, (int16_t)(L15D_ARMIES + L15D_ARMY_SIZE * army));
        l15d_wr16(selected, 2, (int16_t)L15D_ARMY_SEG);
        if (a[L15D_TYPE] == L15D_HERO)
            W2D_CALL(w2d_l15d_heroSite)(army, site);
        else
            W2D_CALL(w2d_l15d_ruinSearch)();
        if (kind == 5) {
            for (uint16_t i = (uint16_t)l15d_rd16(state, L15D_ARMY_COUNT); i-- != 0;) {
                uint8_t *other = l15d_army(map, (int16_t)i);
                if (other[L15D_ARMY_OWNER] != state[L15D_SIDE] || (other[L15D_TASK] & 15) ||
                    !types[6 * (int8_t)other[L15D_TYPE] + 4] || l15d_rd16(other, L15D_X) != x ||
                    l15d_rd16(other, L15D_Y) != y)
                    continue;
                set_flags(other, 0x20, 0xffff);
                W2D_CALL(w2d_l15d_updateArmy)(other);
            }
        }
    }
    set_flags(a, 0x20, 0xffff);
    a[L15D_TASK] &= 0xf0;
    a[L15D_TARGET] &= 1;
    l15d_wr16(a, L15D_ORDER_Y, -1);
    l15d_wr16(a, L15D_ORDER_X, -1);
    W2D_CALL(w2d_l15d_updateArmy)(a);
    return 1;
}
