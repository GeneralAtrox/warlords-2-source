#include "pilot_aa5.h"

W2C_CALLEE_HOOK(int16_t, w2c_citySackValueBlocksaa5, (int16_t city))
W2C_CALLEE_HOOK(void, w2c_beingSackedBlocksaa5, (int16_t city))
W2C_CALLEE_HOOK(uint8_t, w2c_estimateCityAttackBlocksaa5, (int16_t x, int16_t y))

/* game_turn (1.02 8065:225b): the word at 3c04:0x135, at least 1. */
static int16_t gameTurn(const uint8_t *turn)
{
    int16_t t = (int16_t)aa5Word(turn, 0);
    return t < 2 ? 1 : t;
}

/* 1.02 5e97:0000 (FUN_5e97_0000, ai_handle_early_city_sack_or_raze): a computer side that has just taken `city`
   from a human side (side type words at 3c04:0xd0; the earlier owner is a human) in the first nine turns, with
   the AI block's word +0x42 set and the city not the AI's own capital-flag city (word +0x46), sacks it when its
   sack value (63fa:07d0, run as the original) is 200 or more (563e:199c) and razes it otherwise (563e:1864).
   Returns 1 when it did either, else 0. */
int16_t w2c_computerConquestBlock(int16_t city, int16_t previousOwner, const uint8_t *side,
                                  const uint8_t *sideTypes, const uint8_t *turn, const uint8_t *ai)
{
    if (aa5Word(sideTypes, (uint16_t)(aa5Word(side, 0) * 2)) == 0 ||
        aa5Word(sideTypes, (uint16_t)(previousOwner * 2)) != 0 || aa5Word(ai, 0x42) == 0)
        return 0;
    if (gameTurn(turn) >= 10 || (int16_t)aa5Word(ai, 0x46) == city)
        return 0;
    if (W2C_CALL(w2c_citySackValueBlocksaa5)(city) < 200)
        W2C_CALL(w2c_assaultConquestBlocks)(city, 0);
    else
        W2C_CALL(w2c_beingSackedBlocksaa5)(city);
    return 1;
}

/* 1.02 5e97:053f (FUN_5e97_053f, ai_try_city_quick_attack): the computer's quick attack from `city`. The stack
   standing at the city's tile (x + 1 unless the city's AI status byte +0x56 is 7) with at least 8 moves is
   collected (623c:12c9); nothing happens without one, or, with fewer than 4 armies, in status 6 or 7. For each
   neighbour (the table at ds:0x40ea) that is unflagged (byte +0x11e bit 0 clear), not the side's, not the AI's
   word +0x46 city, on terrain class 10, and either neutral or at war (relation bits 0..1 = 2), the attack
   estimate (623c:15c5, the original) is taken; 0 marks the neighbour as a target the weak stack must not
   leave behind (a flag stopping the attack), otherwise it must reach 0x41 or 0x55 (the side's gold word +0 of its
   0x14-byte record under 0x28 and total word below the other total: 0x41), and the best is the lowest
   cost / (moves - 2) + 1, ties to the higher estimate. The stack is ordered to it (623c:0ae7, run as the
   original) and marched to its leader's destination (1a8b:0001, the original). scratch is a spare 16 bytes the
   stack list is lent to the original callee in; they are restored afterwards. */
void w2c_tryQuickCityAttackBlock(int16_t city, uint8_t *scratch, const uint8_t *side, const uint8_t *sides,
                                 const uint8_t *totals, const uint8_t *cities, const uint8_t *classes,
                                 const uint8_t *relations, const uint8_t *ai, uint8_t *map,
                                 const uint8_t *armyCount, uint8_t *state, uint8_t *twoMarked, const uint8_t *nbr)
{
    uint8_t list[16], ids[6], costs[6], saved[16];
    int16_t chosen = -1, bestEstimate = 0, bestQuotient = 100, flag = 0, threshold, found, di;
    int16_t cur = (int16_t)aa5Word(side, 0);
    int16_t x = (int16_t)aa5Word(cities, AA5_CITY(city)), y = (int16_t)aa5Word(cities, (uint16_t)(AA5_CITY(city) + 2));
    uint8_t status = ai[(uint16_t)(0x56 + city)];

    if (status != 7)
        x++;
    if (status == 7 && ai[(uint16_t)(0x182 + city)] < 0xc)
        return;
    if ((int16_t)aa5Word(sides, (uint16_t)(cur * 0x14)) < 0x28 &&
        (int16_t)aa5Word(totals, (uint16_t)(cur * 2)) < (int16_t)aa5Word(totals, (uint16_t)(0x10 + cur * 2)))
        threshold = 0x41;
    else
        threshold = 0x55;
    found = w2c_collectStackAtTile(x, y, list, 8, side, armyCount, map + 0x8880, state, twoMarked);
    if (found == 0)
        return;
    if (found < 4 && (ai[(uint16_t)(0x56 + city)] == 6 || ai[(uint16_t)(0x56 + city)] == 7))
        return;
    aa5Neighbours(nbr, city, ids, costs);
    for (di = 5; di >= 0; --di) {
        uint16_t n = ids[di];
        int16_t estimate, quotient, divisor;
        uint16_t at;

        if (n == 0xff)
            continue;
        if (ai[(uint16_t)(0x11e + n)] & 1)
            continue;
        if (AA5_OWNER(cities, n) == cur)
            continue;
        at = AA5_CITY(n);
        if (classes[map[(uint16_t)(aa5Word(cities, (uint16_t)(at + 2)) * 0xe0 + aa5Word(cities, at) * 2)]] != 0xa)
            continue;
        if ((int16_t)aa5Word(ai, 0x46) == (int16_t)n)
            continue;
        if (AA5_OWNER(cities, n) != 0xf &&
            (relations[(uint16_t)((uint16_t)(cur << 3) + AA5_OWNER(cities, n))] & 3) != 2)
            continue;
        estimate = W2C_CALL(w2c_estimateCityAttackBlocksaa5)((int16_t)aa5Word(cities, at),
                                                              (int16_t)aa5Word(cities, (uint16_t)(at + 2)));
        if (estimate == 0) {
            if ((found < 4 && costs[di] < 0x19) || (found < 6 && costs[di] < 0xf)) {
                flag = 1;
            }
            continue;
        }
        if (estimate < threshold)
            continue;
        divisor = (int16_t)(aa5Word(state, 2) - 2);
        if (divisor < 1)
            divisor = 1;
        quotient = (int16_t)(costs[di] / divisor + 1);
        if (quotient < bestQuotient || (quotient == bestQuotient && estimate > bestEstimate)) {
            chosen = (int16_t)n;
            bestEstimate = estimate;
            bestQuotient = quotient;
        }
    }
    if (flag != 0 || chosen == -1)
        return;
    for (int k = 0; k < 16; ++k) {
        saved[k] = scratch[k];
        scratch[k] = list[k];
    }
    W2C_CALL(w2c_issueCityOrderBlocks)((int16_t *)scratch, 1, chosen, 0);
    for (int k = 0; k < 16; ++k)
        scratch[k] = saved[k];
    {
        const uint8_t *leader = map + aa5Word(state, 0x64);
        W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)aa5Word(leader, 0x12), (int16_t)aa5Word(leader, 0x14), 0);
    }
}

/* 1.02 5e97:04ba (ai_phase_quick_attack): unless the AI block's word +0x48 is set, every city of the current
   side (owner byte +0x15), from the last down, whose AI status byte (+0x56) is in the list of words at ds:0x932
   (ended by -1) and whose byte +0x182 is at least 4, gets a quick attack (5e97:053f). */
void w2c_quickCityAttacksBlock(uint8_t *scratch, const uint8_t *side, const uint8_t *sides, const uint8_t *totals,
                               const uint8_t *cities, const uint8_t *classes, const uint8_t *relations,
                               const uint8_t *ai, uint8_t *map, const uint8_t *armyCount, uint8_t *state,
                               uint8_t *twoMarked, const uint8_t *nbr, const uint8_t *statuses)
{
    uint16_t n;

    if (aa5Word(ai, 0x48) != 0)
        return;
    for (n = aa5Word(cities, 0); n != 0;) {
        int found = 0;
        --n;
        if (AA5_OWNER(cities, n) != (int16_t)aa5Word(side, 0))
            continue;
        for (uint16_t k = 0; aa5Word(statuses, (uint16_t)(k * 2)) != 0xffff; ++k)
            if (ai[(uint16_t)(0x56 + n)] == aa5Word(statuses, (uint16_t)(k * 2)))
                found = 1;
        if (found && ai[(uint16_t)(0x182 + n)] >= 4)
            w2c_tryQuickCityAttackBlock((int16_t)n, scratch, side, sides, totals, cities, classes, relations, ai, map,
                                        armyCount, state, twoMarked, nbr);
    }
}

/* 1.02 5f19:04d2 (FUN_5f19_04d2): of the cities of `opponent` (owner byte +0x15), from the last down, the one with
   the most neighbours (table ds:0x40ea) of that owner, counting itself; a tie is taken on a 1d2-1 roll. Returns
   its index, or -1. */
int16_t w2c_findEnemyStrongholdBlock(W2cRandom *r, int16_t opponent, const uint8_t *cities, const uint8_t *nbr)
{
    int16_t largest = 0, chosen = -1;

    for (uint16_t n = aa5Word(cities, 0); n != 0;) {
        uint8_t ids[6], costs[6];
        int16_t links = 1;
        --n;
        if (AA5_OWNER(cities, n) != opponent)
            continue;
        aa5Neighbours(nbr, (int16_t)n, ids, costs);
        for (int k = 5; k >= 0; --k)
            if (ids[k] != 0xff && AA5_OWNER(cities, ids[k]) == opponent)
                links++;
        if (links > largest || (links == largest && W2C_ROLL(r, 1, 2, -1) != 0)) {
            largest = links;
            chosen = (int16_t)n;
        }
    }
    return chosen;
}

/* 1.02 5f19:058a (FUN_5f19_058a): shortest route costs from city `origin` over the neighbour table, into the
   block the far pointer ds:0x4102 points at: words +0 (reached), +200 (cost) and +400 (expanded) per city. The
   cities are scanned from the last down repeatedly, each reached unexpanded city expanding once, a neighbour
   taking cost + link cost when new or cheaper, until a scan expands nothing. */
void w2c_traceAssaultRoutesBlock(int16_t origin, const uint8_t *cityCount, uint8_t *routes, const uint8_t *nbr)
{
    uint16_t count = aa5Word(cityCount, 0), n;
    int16_t changed;

    for (n = count; n != 0; --n) {
        aa5Put(routes, (uint16_t)((n - 1) * 2), 0);
        aa5Put(routes, (uint16_t)((n - 1) * 2 + 200), 0);
        aa5Put(routes, (uint16_t)((n - 1) * 2 + 400), 0);
    }
    aa5Put(routes, (uint16_t)(origin * 2), 1);
    do {
        changed = 0;
        for (n = count; n != 0;) {
            --n;
            if (aa5Word(routes, (uint16_t)(n * 2)) != 0 && aa5Word(routes, (uint16_t)(n * 2 + 400)) == 0) {
                uint8_t ids[6], costs[6];
                int16_t base = (int16_t)aa5Word(routes, (uint16_t)(n * 2 + 200));
                changed = 1;
                aa5Put(routes, (uint16_t)(n * 2 + 400), 1);
                aa5Neighbours(nbr, (int16_t)n, ids, costs);
                for (int k = 5; k >= 0; --k) {
                    int16_t cost;
                    if (ids[k] == 0xff)
                        continue;
                    cost = (int16_t)(base + costs[k]);
                    if (aa5Word(routes, (uint16_t)(ids[k] * 2)) == 0)
                        aa5Put(routes, (uint16_t)(ids[k] * 2), 1);
                    else if ((int16_t)aa5Word(routes, (uint16_t)(ids[k] * 2 + 200)) <= cost)
                        continue;
                    aa5Put(routes, (uint16_t)(ids[k] * 2 + 200), (uint16_t)cost);
                }
            }
        }
    } while (changed != 0);
}

/* 1.02 5f19:09ca (FUN_5f19_09ca): for assault plan `slot` (0x5c-byte records from AI +0x24c; opponent word +0x24e,
   six objective cities from +0x25a, -1 for none) stores in the words from +0x27e the number of neighbours each
   objective city has that belong to the opponent. */
void w2c_planAssaultMarchBlock(int16_t slot, uint8_t *ai, const uint8_t *cities, const uint8_t *nbr)
{
    uint16_t plan = (uint16_t)(slot * 0x5c);
    int16_t opponent = (int16_t)aa5Word(ai, (uint16_t)(plan + 0x24e));

    for (int k = 0; k < 6; ++k) {
        int16_t city = (int16_t)aa5Word(ai, (uint16_t)(plan + k * 2 + 0x25a)), count = 0;
        uint8_t ids[6], costs[6];
        if (city == -1)
            continue;
        aa5Neighbours(nbr, city, ids, costs);
        for (int j = 5; j >= 0; --j)
            if (ids[j] != 0xff && AA5_OWNER(cities, ids[j]) == opponent)
                count++;
        aa5Put(ai, (uint16_t)(plan + k * 2 + 0x27e), (uint16_t)count);
    }
}
