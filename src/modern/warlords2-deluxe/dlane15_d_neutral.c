#include "dlane15_d.h"

#include <string.h>

/* 2.2.4 6fc5:0359. A city still pushing out to neutral cities (posture 3) whose nearby neutral cities are all
   marked out of reach (plan flag bit 0) goes back to posture 2. The original's 21-byte Ghidra body runs to 0416;
   6fc5:03b8 is inside its JMP at 03b7. */
void w2d_closeBlockedNeutralPosturesBlocks(const uint8_t *state, uint8_t *plan, uint8_t *work)
{
    for (uint16_t city = (uint16_t)l15d_rd16(state, L15D_CITY_COUNT); city-- != 0;) {
        if (l15d_cityOwner(state, (int16_t)city) != state[L15D_SIDE] || plan[L15D_POSTURE + city] != 3)
            continue;
        int16_t found = W2D_CALL(w2d_l15d_findNearby)((int16_t)city, work, NULL);
        uint8_t nearby[6];
        memcpy(nearby, work, sizeof nearby);
        memset(work, 0, sizeof nearby);
        if (!found)
            continue;
        int open = 0;
        for (int i = 6; i-- > 0;) {
            int target = nearby[i];
            if (target == 255)
                continue;
            if (l15d_cityOwner(state, (int16_t)target) == 15 && !(plan[L15D_CITY_FLAGS + target] & 1))
                open = 1;
        }
        if (!open)
            plan[L15D_POSTURE + city] = 2;
    }
}

/* 2.2.4 6fc5:0c17. Sends the idle armies standing on a city out to search, fastest first, after keeping a reserve
   that grows with a nearby enemy, a defensive plan and the extra-garrison counters. With flyers set only flying
   types go; heroes stay home while an assault group is active. */
void w2d_sendCitySearchArmiesBlocks(int16_t city, int16_t flyers, const uint8_t *state, uint8_t *map,
                                    const uint8_t *plan, const uint8_t *types, const uint8_t *abort)
{
    int16_t x = l15d_cityX(state, city), y = l15d_cityY(state, city);
    int16_t distance = W2D_CALL(w2d_l15d_playerDistance)(x, y, -1);
    int assault = 0;
    for (int i = 4; i-- > 0;) {
        if (l15d_rd16(plan, (uint32_t)(L15D_ASSAULTS + L15D_ASSAULT_SIZE * i)))
            assault = 1;
    }
    int16_t reserve = (int16_t)((distance < 15 ? 1 : 0) + (distance < 5 ? 2 : 0));
    if (l15d_rd16(plan, L15D_DEFENSIVE))
        reserve = (int16_t)(reserve + 2);
    int16_t extra = 0;
    for (int i = 8; i-- > 0;)
        extra = (int16_t)(extra + l15d_rd16(plan, (uint32_t)(L15D_EXTRA + 2 * i)));
    reserve = (int16_t)(reserve + (extra > 2 ? 2 : extra));
    int16_t keep = reserve, count = 0;
    int16_t chosen[8], found[8];
    for (int i = 8; i-- > 0;)
        chosen[i] = found[i] = -1;
    for (uint16_t i = (uint16_t)l15d_rd16(state, L15D_ARMY_COUNT); i-- != 0;) {
        const uint8_t *a = l15d_army(map, (int16_t)i);
        if (a[L15D_ARMY_OWNER] != state[L15D_SIDE] || ((a[L15D_TASK] >> 4) & 7) || (l15d_rd16(a, L15D_FLAGS) & 0x40))
            continue;
        if (a[L15D_TYPE] == L15D_HERO && assault)
            continue;
        if (a[L15D_TASK] & 15)
            continue;
        if (flyers && !types[6 * (int8_t)a[L15D_TYPE]])
            continue;
        if (l15d_rd16(a, L15D_X) != x || l15d_rd16(a, L15D_Y) != y)
            continue;
        if (keep) {
            --keep;
            continue;
        }
        found[count++] = (int16_t)i;
        if (count >= 8)
            break;
    }
    if (!count)
        return;
    for (int next = 0;; ++next) {
        int16_t best = -1, speed = 0;
        for (int i = 8; i-- > 0;) {
            if (found[i] == -1)
                continue;
            int16_t own = (int8_t)l15d_army(map, found[i])[L15D_SPEED];
            if (own > speed) {
                best = (int16_t)i;
                speed = own;
            }
        }
        if (best == -1)
            break;
        chosen[next] = found[best];
        found[best] = -1;
    }
    for (;;) {
        for (int i = 8; i-- > 0;)
            found[i] = -1;
        for (int i = 0; i < 8; ++i) {
            if (chosen[i] != -1) {
                found[0] = chosen[i];
                chosen[i] = -1;
                break;
            }
        }
        if (found[0] == -1)
            return;
        if (!reserve && l15d_rd16(state, L15D_HIDDEN) && W2D_CALL(w2d_l15d_playerDistance)(x, y, -1) < 15)
            return;
        W2D_CALL(w2d_l15d_searchArmy)(found[0], city);
        if (*abort)
            return;
    }
}

/* 2.2.4 6fc5:0f7c. Gives the army a search order, then keeps moving it while it moves, has four or more moves
   left, keeps its search flag and has turns left from moves / 5 + 1. Warlords III 0.10b Aisearch.cpp:171
   moveThisSearchArmy (the #if 0 body). work holds the order list the original keeps on its stack. */
void w2d_moveThisSearchArmyBlocks(int16_t army, int16_t city, uint8_t *map, const uint8_t *abort, uint8_t *work)
{
    l15d_list(work, army);
    W2D_CALL(w2d_l15d_orderGroup)(work, 4, 0, 0x20);
    memset(work, 0, 16);
    const uint8_t *a = l15d_army(map, army);
    int16_t times = (int16_t)((int8_t)a[L15D_MOVES] / 5 + 1);
    while ((int8_t)a[L15D_MOVES] >= 2) {
        int16_t x = l15d_rd16(a, L15D_X), y = l15d_rd16(a, L15D_Y);
        W2D_CALL(w2d_l15d_searchArmy2)(army, city);
        if (*abort)
            return;
        if ((l15d_rd16(a, L15D_X) == x && l15d_rd16(a, L15D_Y) == y) || (int8_t)a[L15D_MOVES] < 4 || !times ||
            !(l15d_rd16(a, L15D_FLAGS) & 0x20))
            return;
        --times;
    }
}

/* 2.2.4 6fc5:107e. One search step: go for the best square the map scan finds, or a city or site it found when
   that is not taken; a flyer may head for a marked city; otherwise the home city's nearest unassigned neutral
   city; otherwise the army drops its search order. work is the 100-byte en-route table, left zero. */
void w2d_moveThisSearchArmy2Blocks(int16_t army, int16_t city, const uint8_t *state, uint8_t *map,
                                   const uint8_t *types, const uint8_t *abort, uint8_t *work)
{
    int16_t x = 0, y = 0, kind = 0, nx = 0, ny = 0;
    uint8_t *a = l15d_army(map, army);
    if (W2D_CALL(w2d_l15d_scanMap)(army, &x, &y, &kind, &nx, &ny)) {
        if (kind == 1 && W2D_CALL(w2d_l15d_takeCity)(army, nx, ny))
            return;
        if (kind == 2 && W2D_CALL(w2d_l15d_takeSite)(army, nx, ny))
            return;
        if ((kind != 0 && kind != 1 && kind != 2) || *abort)
            return;
        W2D_CALL(w2d_l15d_moveTo)(army, x, y);
        return;
    }
    if (types[6 * (int8_t)a[L15D_TYPE]] && W2D_CALL(w2d_l15d_findCity)(army, &x, &y)) {
        W2D_CALL(w2d_l15d_moveTo)(army, x, y);
        return;
    }
    if (city != -1) {
        int16_t target = W2D_CALL(w2d_l15d_unassignedCity)(city, work);
        if (target != 255) {
            W2D_CALL(w2d_l15d_moveTo)(army, l15d_cityX(state, target), l15d_cityY(state, target));
            return;
        }
    }
    a[L15D_TASK] &= 0xf0;
    a[L15D_TARGET] &= 1;
    l15d_wr16(a, L15D_FLAGS, (int16_t)(l15d_rd16(a, L15D_FLAGS) & 0xffdf));
    l15d_wr16(a, L15D_ORDER_Y, -1);
    l15d_wr16(a, L15D_ORDER_X, -1);
    a[L15D_GROUP] = 0;
    if (l15d_rd16(a, L15D_X) != -1)
        W2D_CALL(w2d_l15d_updateArmy)(a);
}
