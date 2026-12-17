#include "dlane15_b.h"

static int alive_computer(const uint8_t *state, int16_t side)
{
    return l15b_side_word(state, L15B_ALIVE, side) && l15b_side_word(state, L15B_LEVELS, side);
}

/* Ranks the living computer sides by their capital's distance from the human capital at (x, y): the nearest
   gets 0. */
static void rank_by_distance(const uint8_t *state, int16_t x, int16_t y, int16_t *rank)
{
    int16_t next = 0;
    for (;;) {
        int16_t best = 10000, pick = -1;
        for (int16_t s = 7; s >= 0; --s) {
            uint16_t capital = (uint16_t)(L15B_CAPITAL + s * 20);
            int16_t distance;
            if (!l15b_side_word(state, L15B_ALIVE, s) || rank[s] != -1 || !l15b_side_word(state, L15B_LEVELS, s))
                continue;
            distance = W2D_CALL(w2d_l15b_lordsDistance)(x, y, l15b_rd16(state, capital),
                                                        l15b_rd16(state, (uint16_t)(capital + 2)));
            if (distance < best) {
                best = distance;
                pick = s;
            }
        }
        if (pick == -1)
            return;
        rank[pick] = next++;
    }
}

/* 2.2.4 692e:07b3: with a human side alive (the highest-numbered one), the computer sides nearest its capital
   turn on it: their number is the human's word at ds:0x8274 divided by a fifteenth of the city count (at least 1),
   plus one. When the current side is among them its attitude to the human becomes 2 and its row is sent
   (1762:18c6). Afterwards the current side drops its attitude to every computer side when either of the two is at
   war with a living side that is not level 1. */
void w2d_rallyAgainstHumanBlocks(uint8_t *state, const uint8_t *threat)
{
    int16_t rank[8], war[8];
    int16_t cur = l15b_rd16(state, L15B_SIDE);
    int16_t share = (int16_t)(l15b_rd16(state, L15B_CITY_COUNT) / 15);
    int16_t human = -1, count;
    if (share < 1)
        share = 1;
    for (int16_t s = 7; s >= 0; --s)
        rank[s] = -1;
    for (int16_t s = 7; s >= 0; --s) {
        if (l15b_side_word(state, L15B_ALIVE, s) && !l15b_side_word(state, L15B_LEVELS, s)) {
            human = s;
            break;
        }
    }
    if (human == -1)
        return;
    count = (int16_t)(l15b_rd16(threat, (uint16_t)(human * 2)) / share + 1);
    rank_by_distance(state, l15b_rd16(state, (uint16_t)(L15B_CAPITAL + human * 20)),
                     l15b_rd16(state, (uint16_t)(L15B_CAPITAL + 2 + human * 20)), rank);
    while (count != 0) {
        int16_t best = 1000, pick = -1;
        for (int16_t s = 7; s >= 0; --s) {
            if (l15b_side_word(state, L15B_ALIVE, s) && rank[s] != -1 && l15b_side_word(state, L15B_LEVELS, s) &&
                rank[s] < best) {
                pick = s;
                best = rank[s];
            }
        }
        if (pick == -1)
            break;
        rank[pick] = -1;
        --count;
        if (cur == pick) {
            uint16_t at = l15b_rel(pick, human);
            state[at] = (uint8_t)(state[at] & 0xf3);
            state[at] = (uint8_t)(state[at] | 8);
            W2D_CALL(w2d_l15b_sendDiplomacyRow)(pick);
        }
    }
    for (int16_t s = 7; s >= 0; --s)
        war[s] = 0;
    for (int16_t s = 7; s >= 0; --s) {
        if (!alive_computer(state, s))
            continue;
        for (int16_t other = 7; other >= 0; --other) {
            if (!l15b_side_word(state, L15B_ALIVE, other) ||
                l15b_rd16(state, (uint16_t)(L15B_LEVELS + other * 2)) == 1)
                continue;
            if ((state[l15b_rel(s, other)] & 3) == 2)
                war[s] = 1;
        }
    }
    for (int16_t s = 7; s >= 0; --s) {
        if (alive_computer(state, s) && (war[cur] || war[s])) {
            uint16_t at = l15b_rel(cur, s);
            state[at] = (uint8_t)(state[at] & 0xf3);
        }
    }
}

/* 2.2.4 692e:0b0b: whether the current computer side may attack city `city`. A neutral city may always be
   attacked, so may a human side's with word 3ba8:0x116 set. Otherwise the relation (low two bits) to the owner
   decides: 2 yes, 3 no, 1 when bit 0 of the plan's word +0xc is set, 0 when that bit is set and the side is at
   war with nobody, or only with the owner. */
int16_t w2d_mayAttackCityBlocks(int16_t city, const uint8_t *state, const uint8_t *plan)
{
    int16_t cur = l15b_rd16(state, L15B_SIDE);
    int16_t owner = (int8_t)state[(uint16_t)((uint16_t)(city * L15B_CITY_SIZE) + L15B_CITIES + 0x15)];
    int16_t wars = 0, enemy = 0;
    if (owner == 15)
        return 1;
    if (l15b_rd16(state, L15B_RALLY) && !l15b_side_word(state, L15B_LEVELS, owner))
        return 1;
    for (int16_t s = 7; s >= 0; --s) {
        if (l15b_side_word(state, L15B_ALIVE, s) && (state[l15b_rel(cur, s)] & 3) == 2) {
            enemy = s;
            ++wars;
        }
    }
    switch (state[l15b_rel(cur, owner)] & 3) {
    case 0:
        if ((wars == 0 || (wars == 1 && enemy == owner)) && (plan[0xc] & 1))
            return 1;
        return 0;
    case 1:
        return (plan[0xc] & 1) ? 1 : 0;
    case 2:
        return 1;
    default:
        return 0;
    }
}

/* 2.2.4 692e:0d6a: with diplomacy on (word 3ba8:0x11c), the plan's word +0x38 set and the current side a computer,
   whether a living human side whose policy word (ds:0x7d32) is set is at war (relation 2) with `opponent`. */
int16_t w2d_avoidHumanConflictBlocks(int16_t opponent, const uint8_t *state, const uint8_t *plan,
                                     const uint8_t *policy)
{
    int16_t found = 0;
    if (!l15b_rd16(state, L15B_DIPLOMACY) || !l15b_rd16(plan, 0x38))
        return 0;
    if (!l15b_side_word(state, L15B_LEVELS, l15b_rd16(state, L15B_SIDE)))
        return 0;
    for (int16_t s = 7; s >= 0; --s) {
        if (l15b_side_word(state, L15B_ALIVE, s) && !l15b_side_word(state, L15B_LEVELS, s) &&
            (state[l15b_rel(opponent, s)] & 3) == 2 && l15b_rd16(policy, (uint16_t)(s * 2)) != 0)
            found = 1;
    }
    return found;
}
