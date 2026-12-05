#include "pilot_t.h"

W2C_CALLEE_HOOK(void, w2c_claimNearbyRegionBlocks, (void))
W2C_CALLEE_HOOK(int16_t, w2c_pickAssaultOpponentBlocks, (int16_t arg))
W2C_CALLEE_HOOK(int16_t, w2c_avoidHumanConflictBlocks, (int16_t side))
W2C_CALLEE_HOOK(void, w2c_cancelAssaultBlocks, (int16_t index, int16_t arg))

static uint16_t rd16(const uint8_t *p, uint16_t at)
{
    return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8);
}

static void wr16(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

#define CUR rd16(side, 0)
#define REL(a, b) relations[(uint16_t)((uint16_t)((a) << 3) + (uint16_t)(b))]
#define PRESENT(s) (rd16(present, (uint16_t)((s) * 2)) != 0)
#define TYPE(s) rd16(sideTypes, (uint16_t)((s) * 2))
#define ATTITUDE(a, b) ((REL(a, b) >> 2) & 3)

static void setAttitude(uint8_t *relations, uint16_t a, uint16_t b, uint8_t bits)
{
    REL(a, b) = (uint8_t)(REL(a, b) & 0xf3);
    REL(a, b) = (uint8_t)(REL(a, b) | bits);
}

/* The three 8-word tables at ds:0x4090 (the side's own cities holding a neighbour's), 0x40a0 (cities per owner)
   and 0x40b0 (cities per owner with flag bit 0 clear) are one block; word s of table t is tally +0x10*t + 2*s. */
static void countCities(const uint8_t *side, const uint8_t *cityBlock, const uint8_t *map, const uint8_t *classes,
                        const uint8_t *ai, uint8_t *tally, int16_t *grassland)
{
    uint16_t n = rd16(cityBlock, 0);
    while (n != 0) {
        const uint8_t *city;
        uint16_t own, other;
        --n;
        city = cityBlock + (uint16_t)(2 + n * 0x41);
        if (classes[map[(uint16_t)(rd16(city, 2) * 0xe0 + rd16(city, 0) * 2)]] == 10)
            ++*grassland;
        if (city[0x15] == 0xf)
            continue;
        own = (uint16_t)(int16_t)(int8_t)city[0x15];
        wr16(tally, (uint16_t)(0x10 + own * 2), (uint16_t)(rd16(tally, (uint16_t)(0x10 + own * 2)) + 1));
        if ((ai[(uint16_t)(0x11e + n)] & 1) == 0)
            wr16(tally, (uint16_t)(0x20 + own * 2), (uint16_t)(rd16(tally, (uint16_t)(0x20 + own * 2)) + 1));
        if (own == CUR) {
            if (city[0x2f] == 0xf)
                continue;
            other = city[0x2f];
        } else {
            if (city[0x2f] != CUR)
                continue;
            other = own;
        }
        wr16(tally, (uint16_t)(other * 2), (uint16_t)(rd16(tally, (uint16_t)(other * 2)) + 1));
    }
}

/* 1.02 558d:0000 (ai_phase_diplomacy): the AI side's diplomacy phase. Relation bytes at 3c04:0x153b are
   [from * 8 + to]: bits 0..1 one attitude, bits 2..3 the one this sets (0 none, 1, 2, 3). claimNearbyRegion
   (558d:0917) runs first and the phase ends at once while word 3c04:0x11c is 0. pickAssaultOpponent (5f19:0e04)
   gives the enemy kept in ds:0x408e. Per side the tallies are rebuilt from the cities, attitudes are set from
   them against the AI block (far pointer ds:0x40ee), the enemy, the AI's assault slots and the side holding most
   cities relative to its threshold, then computer sides are checked with avoidHumanConflict (558d:0a6e),
   cancelAssault (563e:066d) is called for slots whose target ended with no attitude. The four callees run as
   the original code. Words are 16-bit throughout, so the +8 and +10 tests only fire on wrap-around. */
void w2c_aiDiplomacyPhase(const uint8_t *side, const uint8_t *sideTypes, const uint8_t *present,
                          const uint8_t *flag11c, const uint8_t *flag116, uint8_t *relations,
                          const uint8_t *cityBlock, const uint8_t *map, const uint8_t *classes, uint8_t *ai,
                          uint8_t *enemy, uint8_t *tally, const uint8_t *allowed)
{
    int16_t left[8], right[8], mark[8];
    int16_t grassland = 0, si, i, best, pick;
    int human = TYPE(CUR) == 0;
    W2C_CALL(w2c_claimNearbyRegionBlocks)();
    if (rd16(flag11c, 0) == 0)
        return;
    wr16(enemy, 0, (uint16_t)W2C_CALL(w2c_pickAssaultOpponentBlocks)(0));
    for (si = 7; si >= 0; --si) {
        int attitude;
        REL(CUR, si) = (uint8_t)(REL(CUR, si) & 0xf3);
        wr16(tally, (uint16_t)(si * 2), 0);
        wr16(tally, (uint16_t)(0x10 + si * 2), 0);
        wr16(tally, (uint16_t)(0x20 + si * 2), 0);
        left[si] = right[si] = 0;
        attitude = ATTITUDE(si, CUR);
        if (attitude == 0)
            left[si] = 1;
        else if (attitude == 2)
            right[si] = 1;
    }
    countCities(side, cityBlock, map, classes, ai, tally, &grassland);
    for (si = 7; si >= 0; --si) {
        int16_t span, held = (int16_t)rd16(tally, (uint16_t)(si * 2));
        if (CUR == si || !PRESENT(si))
            continue;
        span = (int16_t)((left[si] - right[si]) * 2);
        if (held >= (int16_t)(span + 4))
            setAttitude(relations, CUR, si, 4);
        else if (held >= (int16_t)(span + 8))
            setAttitude(relations, CUR, si, 8);
    }
    for (si = 7; si >= 0; --si) {
        int16_t span, strength;
        if (CUR == si || !PRESENT(si))
            continue;
        strength = (int16_t)(rd16(ai, (uint16_t)(si * 2 + 0x3ec)) + rd16(ai, (uint16_t)(si * 2 + 0x40c)) * 4 +
                             rd16(ai, (uint16_t)(si * 2 + 0x3bc)) * 2);
        span = (int16_t)((left[si] - right[si]) * 2);
        if ((int16_t)(span + 5) <= strength) {
            int attitude = ATTITUDE(CUR, si);
            setAttitude(relations, CUR, si, (uint8_t)((attitude <= 1 ? 1 : attitude) << 2));
        } else if ((int16_t)(span + 10) <= strength) {
            setAttitude(relations, CUR, si, 8);
        }
    }
    if (rd16(enemy, 0) != 0xffff)
        setAttitude(relations, CUR, rd16(enemy, 0), 8);
    for (si = 3; si >= 0; --si) {
        if (rd16(ai, (uint16_t)(si * 0x5c + 0x24c)) != 0)
            setAttitude(relations, CUR, rd16(ai, (uint16_t)(si * 0x5c + 0x24e)), 8);
    }
    best = 0;
    pick = -1;
    for (si = 7; si >= 0; --si) {
        int16_t count, percent, threshold;
        if (!PRESENT(si))
            continue;
        count = (int16_t)rd16(tally, (uint16_t)(0x10 + si * 2));
        percent = (int16_t)((int16_t)(count * 100) / (grassland < 1 ? 1 : grassland));
        threshold = TYPE(si) == 0 ? (int16_t)rd16(ai, 0x44) : 0x32;
        if (count > best && percent > threshold) {
            best = count;
            pick = si;
        }
    }
    if (pick != -1 && CUR != (uint16_t)pick) {
        for (si = 7; si >= 0; --si) {
            if (!PRESENT(si))
                continue;
            if (si == pick || (uint16_t)si == rd16(enemy, 0))
                setAttitude(relations, CUR, si, 8);
            else
                REL(CUR, si) = (uint8_t)(REL(CUR, si) & 0xf3);
        }
    }
    if (!human && rd16(ai, 0x38) != 0) {
        int any = 0;
        for (si = 7; si >= 0; --si) {
            if (PRESENT(si) && TYPE(si) != 0 && CUR != si && ATTITUDE(CUR, si) != 0 &&
                W2C_CALL(w2c_avoidHumanConflictBlocks)(si) != 0)
                REL(CUR, si) = (uint8_t)(REL(CUR, si) & 0xf3);
        }
        for (si = 7; si >= 0; --si) {
            if (PRESENT(si) && TYPE(si) != 1 && (REL(CUR, si) & 3) == 2)
                any = 1;
        }
        if (any) {
            for (si = 7; si >= 0; --si) {
                if (PRESENT(si) && TYPE(si) == 1 && rd16(allowed, (uint16_t)(si * 2)) != 0)
                    REL(CUR, si) = (uint8_t)(REL(CUR, si) & 0xf3);
            }
        }
    }
    if (!human && rd16(flag116, 0) != 0) {
        for (i = 0; i < 8; ++i)
            mark[i] = 0;
        for (si = 7; si >= 0; --si) {
            if (!PRESENT(si) || TYPE(si) == 0)
                continue;
            for (i = 7; i >= 0; --i) {
                if (PRESENT(i) && TYPE(i) != 1 && (REL(si, i) & 3) == 2)
                    mark[si] = 1;
            }
        }
        for (si = 7; si >= 0; --si) {
            if (PRESENT(si) && TYPE(si) != 0 && (mark[CUR] != 0 || mark[si] != 0))
                REL(CUR, si) = (uint8_t)(REL(CUR, si) & 0xf3);
        }
    }
    for (si = 7; si >= 0; --si) {
        if (rd16(tally, (uint16_t)(0x20 + si * 2)) == 0)
            REL(CUR, si) = (uint8_t)(REL(CUR, si) & 0xf3);
    }
    for (si = 3; si >= 0; --si) {
        if (rd16(ai, (uint16_t)(si * 0x5c + 0x24c)) != 0 &&
            ATTITUDE(CUR, rd16(ai, (uint16_t)(si * 0x5c + 0x24e))) == 0)
            W2C_CALL(w2c_cancelAssaultBlocks)(si, 0x14);
    }
}
