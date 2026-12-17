#include "dlane15_b.h"

enum { BORDER = 0x00, OWNED = 0x10, VISIBLE = 0x20 };

/* Gives the current side the attitude `bits` (bits 2 and 3 of its relation byte) towards side `to`. */
static void set_attitude(uint8_t *state, int16_t cur, int16_t to, uint8_t bits)
{
    uint16_t at = l15b_rel(cur, to);
    state[at] = (uint8_t)(state[at] & 0xf3);
    state[at] = (uint8_t)(state[at] | bits);
}

static void clear_attitude(uint8_t *state, int16_t cur, int16_t to)
{
    uint16_t at = l15b_rel(cur, to);
    state[at] = (uint8_t)(state[at] & 0xf3);
}

static int16_t attitude(const uint8_t *state, int16_t from, int16_t to)
{
    return (int16_t)((state[l15b_rel(from, to)] >> 2) & 3);
}

static void count_up(uint8_t *tally, uint16_t table, int16_t side)
{
    uint16_t at = (uint16_t)(table + (uint16_t)(side * 2));
    l15b_wr16(tally, at, (int16_t)(l15b_rd16(tally, at) + 1));
}

/* Counts the cities on grassland squares (class 10) and fills the three tallies from the city records, from the
   last city down. */
static int16_t count_cities(const uint8_t *state, const uint8_t *tiles, const uint8_t *plan, uint8_t *tally,
                            int16_t cur)
{
    int16_t grassland = 0;
    int16_t n = l15b_rd16(state, L15B_CITY_COUNT);
    while (n-- != 0) {
        uint16_t city = (uint16_t)(L15B_CITIES + (uint16_t)(n * L15B_CITY_SIZE));
        uint16_t square = (uint16_t)((uint16_t)(l15b_rd16(state, (uint16_t)(city + 2)) * 0xe0) +
                                     (uint16_t)(l15b_rd16(state, city) * 2));
        int16_t owner = (int8_t)state[(uint16_t)(city + 0x15)];
        uint8_t former = state[(uint16_t)(city + 0x2f)];
        if (state[(uint16_t)(L15B_CLASSES + tiles[square])] == 10)
            ++grassland;
        if (owner == 15)
            continue;
        count_up(tally, OWNED, owner);
        if (!(plan[(uint16_t)(0x11e + n)] & 1))
            count_up(tally, VISIBLE, owner);
        if (owner == cur) {
            if (former != 15)
                count_up(tally, BORDER, former);
        } else if (former == (uint16_t)cur) {
            count_up(tally, BORDER, owner);
        }
    }
    return grassland;
}

/* Sets attitudes from the bordering cities and from the plan's three combat records per side. The second test
   of each pair cannot pass once the first failed. */
static void weigh_rivals(uint8_t *state, const uint8_t *plan, const uint8_t *tally, int16_t cur,
                         const int16_t *left, const int16_t *right)
{
    for (int16_t s = 7; s >= 0; --s) {
        int16_t span = (int16_t)((left[s] - right[s]) * 2);
        int16_t border = l15b_rd16(tally, (uint16_t)(BORDER + s * 2));
        if (cur == s || !l15b_side_word(state, L15B_ALIVE, s))
            continue;
        if (border >= (int16_t)(span + 4))
            set_attitude(state, cur, s, 4);
        else if (border >= (int16_t)(span + 8))
            set_attitude(state, cur, s, 8);
    }
    for (int16_t s = 7; s >= 0; --s) {
        int16_t span, strength;
        if (cur == s || !l15b_side_word(state, L15B_ALIVE, s))
            continue;
        strength = (int16_t)((uint16_t)l15b_rd16(plan, (uint16_t)(0x3ec + s * 2)) +
                             (uint16_t)((uint16_t)l15b_rd16(plan, (uint16_t)(0x40c + s * 2)) << 2) +
                             (uint16_t)((uint16_t)l15b_rd16(plan, (uint16_t)(0x3bc + s * 2)) << 1));
        span = (int16_t)((left[s] - right[s]) * 2);
        if ((int16_t)(span + 5) <= strength) {
            uint16_t now = (uint16_t)attitude(state, cur, s);
            set_attitude(state, cur, s, (uint8_t)(((now <= 1 ? 1 : now) & 3) << 2));
        } else if ((int16_t)(span + 10) <= strength) {
            set_attitude(state, cur, s, 8);
        }
    }
}

/* The side holding the most cities, if it holds more than its share of the grassland cities (the plan's word
   +0x44 for a human side, 50 percent for a computer side), or -1. */
static int16_t leading_side(const uint8_t *state, const uint8_t *plan, const uint8_t *tally, int16_t grassland)
{
    int16_t best = 0, pick = -1;
    for (int16_t s = 7; s >= 0; --s) {
        int16_t owned, percent, threshold;
        if (!l15b_side_word(state, L15B_ALIVE, s))
            continue;
        owned = l15b_rd16(tally, (uint16_t)(OWNED + s * 2));
        percent = (int16_t)((int16_t)(owned * 100) / (grassland < 1 ? 1 : grassland));
        threshold = l15b_side_word(state, L15B_LEVELS, s) ? 0x32 : l15b_rd16(plan, 0x44);
        if (owned > best && percent > threshold) {
            best = owned;
            pick = s;
        }
    }
    return pick;
}

/* Keeps a computer side away from computer sides a human is fighting, and from the sides the policy words protect
   while it is at war with a side that is not level 1. */
static void spare_sides(uint8_t *state, const uint8_t *policy, int16_t cur)
{
    int at_war = 0;
    for (int16_t s = 7; s >= 0; --s) {
        if (l15b_side_word(state, L15B_ALIVE, s) && l15b_side_word(state, L15B_LEVELS, s) && cur != s &&
            attitude(state, cur, s) != 0 && W2D_CALL(w2d_l15b_avoidHumanConflict)(s) != 0)
            clear_attitude(state, cur, s);
    }
    for (int16_t s = 7; s >= 0; --s) {
        if (l15b_side_word(state, L15B_ALIVE, s) && l15b_rd16(state, (uint16_t)(L15B_LEVELS + s * 2)) != 1 &&
            (state[l15b_rel(cur, s)] & 3) == 2)
            at_war = 1;
    }
    if (!at_war)
        return;
    for (int16_t s = 7; s >= 0; --s) {
        if (l15b_side_word(state, L15B_ALIVE, s) && l15b_rd16(state, (uint16_t)(L15B_LEVELS + s * 2)) == 1 &&
            l15b_rd16(policy, (uint16_t)(s * 2)) != 0)
            clear_attitude(state, cur, s);
    }
}

/* 2.2.4 692e:0000: the computer side's diplomacy phase. Bits 2 and 3 of each relation byte are the attitude this
   side proposes towards the other. claimUnassignedCityRegion (692e:0bfb) runs first; with diplomacy off (word
   3ba8:0x11c clear) nothing else happens. rank_assault_rivals (6634:0f8e) names the enemy kept at ds:0x7f9e.
   The attitudes are rebuilt from the cities, the plan, the enemy, the plan's four assault slots and the leading
   side; computer sides protected by avoidHumanConflict (692e:0d6a) and the policy words are spared; with word
   3ba8:0x116 set rallyAgainstHuman (692e:07b3) runs; sides whose cities are all hidden get none; assault slots
   whose target ended with none are cancelled (71cd:0709) and the row is sent (1762:18c6). */
void w2d_aiDiplomacyPhaseBlocks(uint8_t *state, const uint8_t *tiles, const uint8_t *plan, uint8_t *enemy,
                                uint8_t *tally, const uint8_t *policy)
{
    int16_t left[8], right[8], grassland, pick;
    int16_t cur = l15b_rd16(state, L15B_SIDE);
    int human = !l15b_side_word(state, L15B_LEVELS, cur);
    W2D_CALL(w2d_l15b_claimRegion)();
    if (!l15b_rd16(state, L15B_DIPLOMACY))
        return;
    l15b_wr16(enemy, 0, W2D_CALL(w2d_l15b_rankRivals)(0));
    for (int16_t s = 7; s >= 0; --s) {
        int16_t towards;
        clear_attitude(state, cur, s);
        l15b_wr16(tally, (uint16_t)(BORDER + s * 2), 0);
        l15b_wr16(tally, (uint16_t)(OWNED + s * 2), 0);
        l15b_wr16(tally, (uint16_t)(VISIBLE + s * 2), 0);
        left[s] = right[s] = 0;
        towards = attitude(state, s, cur);
        if (towards == 0)
            left[s] = 1;
        else if (towards == 2)
            right[s] = 1;
    }
    grassland = count_cities(state, tiles, plan, tally, cur);
    weigh_rivals(state, plan, tally, cur, left, right);
    if (l15b_rd16(enemy, 0) != -1)
        set_attitude(state, cur, l15b_rd16(enemy, 0), 8);
    for (int16_t slot = 3; slot >= 0; --slot) {
        uint16_t record = (uint16_t)(0x24c + slot * 0x5c);
        if (l15b_rd16(plan, record))
            set_attitude(state, cur, l15b_rd16(plan, (uint16_t)(record + 2)), 8);
    }
    pick = leading_side(state, plan, tally, grassland);
    if (pick != -1 && cur != pick) {
        for (int16_t s = 7; s >= 0; --s) {
            if (!l15b_side_word(state, L15B_ALIVE, s))
                continue;
            if (s == pick || s == l15b_rd16(enemy, 0))
                set_attitude(state, cur, s, 8);
            else
                clear_attitude(state, cur, s);
        }
    }
    if (!human && l15b_rd16(plan, 0x38))
        spare_sides(state, policy, cur);
    if (!human && l15b_rd16(state, L15B_RALLY))
        W2D_CALL(w2d_l15b_rallyAgainstHuman)();
    for (int16_t s = 7; s >= 0; --s) {
        if (!l15b_rd16(tally, (uint16_t)(VISIBLE + s * 2)))
            clear_attitude(state, cur, s);
    }
    for (int16_t slot = 3; slot >= 0; --slot) {
        uint16_t record = (uint16_t)(0x24c + slot * 0x5c);
        if (l15b_rd16(plan, record) && attitude(state, cur, l15b_rd16(plan, (uint16_t)(record + 2))) == 0)
            W2D_CALL(w2d_l15b_cancelAssaultPlan)(slot, 0x14);
    }
    W2D_CALL(w2d_l15b_sendDiplomacyRow)(cur);
}
