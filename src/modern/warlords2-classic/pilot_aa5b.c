#include "pilot_aa5.h"

/* The owner byte of city `index` of the block with its count word; -1 reads the byte just before the first
   record, which is relations byte +0x16 (3c04:0x1551). */
static int16_t ownerOf(const uint8_t *cities, const uint8_t *relations, int16_t index)
{
    return index == -1 ? (int16_t)(int8_t)relations[0x16] : AA5_OWNER(cities, index);
}

static int16_t absolute(int16_t v)
{
    return (int16_t)(v < 0 ? (uint16_t)(0 - (uint16_t)v) : (uint16_t)v);
}

static int16_t addWord(int16_t score, uint16_t value)
{
    return (int16_t)((uint16_t)score + value);
}

/* 1.02 5f19:0e04 with its tail at 5f19:147f (ai_pick_enemy): the opponent the current side's next assault plan
   goes after, or -1. Each side starts with a 1d10 roll (from the last side down); owned and unflagged-city
   counts per owner come from the cities, the side's own cities give the affiliation counts, the AI's plans
   (count word +0x24a, records of 0x5c bytes from +0x24c, opponent word +0x24e) count the opponents already
   chosen, an enemy holding the side's capital city gets +20, and a side whose capital (record x, y at +0xe,
   +0x10 of the 0x14-byte side records, found with city_at) the current side holds gets +15. The score adds the
   roll, the AI block's six tables of eight words at +0x3bc (x4), +0x3cc, +0x3dc, +0x3ec (x2), +0x3fc (x2),
   +0x40c (x2), the side's preference word (+0x18 for a human side, else +0x1c/+0x1a/+0x1e by the personality
   word), |difference of the diplomacy words (3c04:0x10e3)| / 8 and |difference of the owned counts| / 4. Then
   the human-advantage rules, the avoid-human check (558d:0a6e, the original), a side not at war when another
   is declared against, no unflagged cities with no plan active, the opening turns (before turn 8, or 4 with
   3c04:0x128 set) with nothing in tables +0x3dc and +0x3fc, and the rival count against the plans on it, each
   zero the score. The highest side with cities wins (never the current side); an occupier of the own capital
   takes it unless a plan-count entry equals it; a side without unflagged cities gives -1. */
int16_t w2c_pickAssaultOpponentBlock_0e04(W2cRandom *r, const uint8_t *side, const uint8_t *sideTypes,
                                          const uint8_t *personality, const uint8_t *flag116,
                                          const uint8_t *flag128, const uint8_t *present, const uint8_t *sides,
                                          const uint8_t *dipScore, const uint8_t *relations,
                                          const uint8_t *cities, const uint8_t *ai, const uint8_t *nbr,
                                          const uint8_t *turn)
{
    int16_t owned[8], seen[8], region[8], claims[8], plans[16], score[8], roll[8], ownsCapital[8], humanWar[8];
    int16_t cur = (int16_t)aa5Word(side, 0), chosen = -1, active = 0, rivals = 0, declared = 0, best, i;
    int16_t capital = aa5CityAt(cities, (int16_t)aa5Word(sides, (uint16_t)(cur * 0x14 + 0xe)),
                                         (int16_t)aa5Word(sides, (uint16_t)(cur * 0x14 + 0x10)));
    int16_t myScore = (int16_t)aa5Word(dipScore, (uint16_t)(cur * 2));
    int16_t occupier;
    uint16_t n;

    for (i = 7; i >= 0; --i) {
        score[i] = seen[i] = owned[i] = ownsCapital[i] = claims[i] = region[i] = plans[i] = 0;
        roll[i] = W2C_ROLL(r, 1, 10, 0);
    }
    for (n = aa5Word(cities, 0); n != 0;) {
        int16_t owner;
        --n;
        owner = AA5_OWNER(cities, n);
        if (owner == 0xf)
            continue;
        owned[owner]++;
        if ((ai[(uint16_t)(0x11e + n)] & 1) == 0)
            seen[owner]++;
        if (owner == cur) {
            uint8_t ids[6], costs[6];
            if (cities[(uint16_t)(AA5_CITY(n) + 0x2f)] != 0xf)
                region[cities[(uint16_t)(AA5_CITY(n) + 0x2f)]]++;
            aa5Neighbours(nbr, (int16_t)n, ids, costs);
            for (int k = 5; k >= 0; --k)
                if (ids[k] != 0xff && AA5_OWNER(cities, ids[k]) != cur &&
                    cities[(uint16_t)(AA5_CITY(ids[k]) + 0x2f)] == cur)
                    claims[owner]++;
        }
    }
    for (n = aa5Word(ai, 0x24a); n != 0;) {
        --n;
        if (aa5Word(ai, (uint16_t)(n * 0x5c + 0x24c)) != 0) {
            plans[(int16_t)aa5Word(ai, (uint16_t)(n * 0x5c + 0x24e))]++;
            active++;
        }
    }
    occupier = ownerOf(cities, relations, capital);
    if (occupier != 0xf && occupier != cur)
        score[occupier] += 20;
    for (i = 7; i >= 0; --i) {
        int16_t held;
        if (owned[i] == 0)
            continue;
        if (cur != i)
            rivals++;
        held = aa5CityAt(cities, (int16_t)aa5Word(sides, (uint16_t)(i * 0x14 + 0xe)),
                                  (int16_t)aa5Word(sides, (uint16_t)(i * 0x14 + 0x10)));
        if (ownerOf(cities, relations, held) == cur)
            ownsCapital[i] = 1;
    }
    for (i = 7; i >= 0; --i) {
        uint16_t word = (uint16_t)i * 2;
        score[i] = addWord(score[i], (uint16_t)roll[i]);
        score[i] = addWord(score[i], (uint16_t)(ownsCapital[i] * 15));
        score[i] = addWord(score[i], (uint16_t)(region[i] * 4));
        score[i] = addWord(score[i], (uint16_t)(claims[i] * 6));
        score[i] = addWord(score[i], (uint16_t)(aa5Word(ai, (uint16_t)(0x3bc + word)) * 4));
        score[i] = addWord(score[i], aa5Word(ai, (uint16_t)(0x3cc + word)));
        score[i] = addWord(score[i], aa5Word(ai, (uint16_t)(0x3dc + word)));
        score[i] = addWord(score[i], (uint16_t)(aa5Word(ai, (uint16_t)(0x3ec + word)) * 2));
        score[i] = addWord(score[i], (uint16_t)(aa5Word(ai, (uint16_t)(0x3fc + word)) * 2));
        score[i] = addWord(score[i], (uint16_t)(aa5Word(ai, (uint16_t)(0x40c + word)) * 2));
        if (aa5Word(sideTypes, (uint16_t)(cur * 2)) == 0)
            score[i] = addWord(score[i], aa5Word(ai, 0x18));
        else if (aa5Word(personality, (uint16_t)(cur * 2)) == 2)
            score[i] = addWord(score[i], aa5Word(ai, 0x1e));
        else if (aa5Word(personality, (uint16_t)(cur * 2)) == 1)
            score[i] = addWord(score[i], aa5Word(ai, 0x1a));
        else if (aa5Word(personality, (uint16_t)(cur * 2)) == 0)
            score[i] = addWord(score[i], aa5Word(ai, 0x1c));
        score[i] = addWord(score[i],
                           (uint16_t)(absolute((int16_t)(myScore - (int16_t)aa5Word(dipScore, word))) / 8));
        score[i] = addWord(score[i], (uint16_t)(absolute((int16_t)(owned[cur] - owned[i])) / 4));
    }
    for (i = 7; i >= 0; --i)
        if (aa5Word(present, (uint16_t)(i * 2)) != 0 && cur != i && (relations[(uint16_t)(cur * 8 + i)] & 0xc) == 8)
            declared = 1;
    if (aa5Word(flag116, 0) != 0 && aa5Word(sideTypes, (uint16_t)(cur * 2)) != 0) {
        for (i = 7; i >= 0; --i)
            humanWar[i] = 0;
        for (i = 7; i >= 0; --i) {
            if (aa5Word(present, (uint16_t)(i * 2)) == 0 || aa5Word(sideTypes, (uint16_t)(i * 2)) == 0)
                continue;
            for (int j = 7; j >= 0; --j)
                if (aa5Word(present, (uint16_t)(j * 2)) != 0 && aa5Word(sideTypes, (uint16_t)(j * 2)) != 1 &&
                    (relations[(uint16_t)(i * 8 + j)] & 3) == 2)
                    humanWar[i] = 1;
        }
        for (i = 7; i >= 0; --i)
            if (aa5Word(present, (uint16_t)(i * 2)) != 0 && aa5Word(sideTypes, (uint16_t)(i * 2)) != 0 &&
                (humanWar[cur] != 0 || humanWar[i] != 0))
                score[i] = 0;
    }
    for (i = 7; i >= 0; --i) {
        int16_t sum = (int16_t)(aa5Word(ai, (uint16_t)(0x3dc + i * 2)) + aa5Word(ai, (uint16_t)(0x3fc + i * 2)));
        int16_t limit = aa5Word(flag128, 0) == 0 ? 8 : 4;
        int16_t t = (int16_t)aa5Word(turn, 0);
        if (W2C_CALL(w2c_avoidHumanConflictBlocks)(i) != 0)
            score[i] = 0;
        if (declared && (relations[(uint16_t)(cur * 8 + i)] & 0xc) == 0)
            score[i] = 0;
        if (active == 0 && seen[i] == 0)
            score[i] = 0;
        if ((t < 2 ? 1 : t) < limit && sum == 0)
            score[i] = 0;
        if (rivals > 1 && owned[i] / 4 < plans[i])
            score[i] = 0;
    }
    score[cur] = 0;
    best = 0;
    for (i = 7; i >= 0; --i)
        if (owned[i] != 0 && best < score[i]) {
            best = score[i];
            chosen = i;
        }
    occupier = ownerOf(cities, relations, capital);
    if (occupier != 0xf && occupier != cur) {
        int blocked = 0;
        for (n = aa5Word(ai, 0x24a); n != 0;) {
            --n;
            if (occupier == plans[n])
                blocked = 1;
        }
        if (!blocked)
            chosen = occupier;
    }
    if (chosen != -1 && seen[chosen] == 0)
        chosen = -1;
    return chosen;
}
