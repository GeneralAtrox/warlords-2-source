#include "pilot_x4.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

static uint8_t *armyAt(uint8_t *armies, uint16_t index)
{
    return armies + (uint16_t)(index * 0x16);
}

/* A word of the record the far pointer ds:0x5e62 points at. The pointer is null after 623c:14d3 found no army in
   the party; the original then reads the words at 0000:0012 and 0000:0014, which hold 0 in the checker. */
static uint16_t leaderWord(uint8_t **leader, uint16_t at)
{
    return *leader == NULL ? 0 : word16(*leader, at);
}

/* 1.02 57ea:06c7 (send_group_to_neutral_cities): orders the party (8 army indices, -1 none) toward the best
   neutral neighbour of `city`, and again from there while that city is the current side's, the AI block's word
   +0x48 is zero and the nearest other army is 10 or more away. First it drops party members not of the current
   side (word 3c04:0x110) and, while 3c04:0x11a is set, marks the rest (623c:14d3, an original callee: it
   rewrites the stack-marking block ds:0x5dfe, whose last four bytes are the leader pointer). Each neighbour of
   the current city (w2c_neutralNeighboursBlock) that is not flagged (AI byte +0x11e bit 0) and has a signed
   reservation below 3 scores 1d10 + its link cost + 10 * reservation, + 10 over cost 0x28, + 30 over 0x32,
   + (100 - safety); safety is 623c:15c5 of its tile while 3c04:0x11a is set (it then needs at least 0x4b),
   else it stays as it was (100 at the start). The lowest score wins. With a winner, its reservation grows by
   `delta`, ds:0x7c6 takes it and ds:0x40c0 `city`, the party goes to it (623c:0ae7 kind 1, flag 0x80) and the
   leader's stack marches (1a8b:0001 at its +0x12, +0x14). Without one, while 3c04:0x124 is set and ds:0x40c0
   is `city`, the party goes to the target in ds:0x7c6. *outFlag is cleared when a neighbour is considered. */
void w2c_sendToPassiveNeutralBlock(W2cRandom *r, int16_t city, int16_t delta, uint8_t *reservations,
                                   int16_t *party, int16_t *outFlag, const uint8_t *side, const uint8_t *flag11a,
                                   const uint8_t *flag124, const uint8_t *ai, const uint8_t *cities,
                                   const uint8_t *links, const uint8_t *tiles, const uint8_t *classes,
                                   const uint8_t *armyCount, const uint8_t *armies, uint8_t *lastTarget,
                                   uint8_t *lastCity, uint8_t **leader)
{
    int16_t safety = 0x64, current = city;
    uint8_t neighbours[6], costs[6];
    (void)r;
    (void)armyCount; /* read by the original 57ea:0a3e it calls */
    for (;;) {
        for (int16_t i = 7; i >= 0; i--) {
            if (party[i] == -1)
                continue;
            if ((int16_t)(int8_t)armies[(uint16_t)(party[i] * 0x16 + 5)] == (int16_t)word16(side, 0))
                continue;
            party[i] = -1;
        }
        if (word16(flag11a, 0) != 0)
            W2C_CALL(w2c_markStackArmyPointersBlocks)(party);
        int16_t best = -1, bestScore = 0x3e8;
        if (w2c_neutralNeighboursBlock(current, neighbours, costs, links, ai, cities, tiles, classes) == 0)
            return;
        for (int16_t slot = 5; slot >= 0; slot--) {
            uint16_t neighbour = neighbours[slot];
            if (neighbour == 0xff || (ai[(uint16_t)(neighbour + 0x11e)] & 1) != 0)
                continue;
            *outFlag = 0;
            const uint8_t *record = cities + (uint16_t)(neighbour * 0x41);
            int16_t reserved = (int8_t)reservations[neighbour];
            if (reserved >= 3)
                continue;
            if (word16(flag11a, 0) != 0)
                safety = W2C_CALL(w2c_attackedPercentBlocks)((int16_t)word16(record, 0),
                                                               (int16_t)word16(record, 2));
            if (safety < 0x4b)
                continue;
            int16_t score = W2C_ROLL(r, 1, 10, 0);
            score = (int16_t)(score + costs[slot] + reserved * 10);
            if (costs[slot] > 0x28)
                score = (int16_t)(score + 10);
            if (costs[slot] > 0x32)
                score = (int16_t)(score + 0x1e);
            score = (int16_t)(score + 0x64 - safety);
            if (score < bestScore) {
                bestScore = score;
                best = (int16_t)neighbour;
            }
        }
        if (best == -1) {
            if (word16(flag124, 0) != 0 && (int16_t)word16(lastCity, 0) == city &&
                (int16_t)word16(lastTarget, 0) != -1)
                W2C_CALL(w2c_issueCityOrderBlocks)(party, 1, (int16_t)word16(lastTarget, 0), 0x80);
            return;
        }
        reservations[best] = (uint8_t)(reservations[best] + delta);
        put16(lastTarget, 0, (uint16_t)best);
        put16(lastCity, 0, (uint16_t)city);
        W2C_CALL(w2c_issueCityOrderBlocks)(party, 1, best, 0x80);
        W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)leaderWord(leader, 0x12),
                                               (int16_t)leaderWord(leader, 0x14), 0);
        const uint8_t *target = cities + (uint16_t)(best * 0x41);
        if ((int16_t)(int8_t)target[0x15] != (int16_t)word16(side, 0) || word16(ai, 0x48) != 0)
            return;
        current = best;
        if (W2C_CALL(w2c_nearestArmyDistanceBlocksx4)((int16_t)word16(target, 0), (int16_t)word16(target, 2), -1) < 10)
            return;
    }
}

/* 1.02 57ea:00b5 (ai_neutral_targets): one pass over the current side's cities (3c04:0x157b of them, last first;
   owner byte +0x15 against the word 3c04:0x110). With `flag` set only cities in state 1 (AI byte +0x56 + city)
   are looked at. State 1 is first examined (5ca7:023f, city, 1) and becomes 3. A city with no neutral neighbour
   falls from state 3 or 2 to 4 and is passed over while 3c04:0x128 is set, unless in state 5 on turn 5 or
   earlier. Every other city counts: its group is mustered (w2c_musterNeutralGroupBlock) and, when that sent
   something, its units are as well (w2c_musterNeutralSinglesBlock, flag set after turn 10) and the state is 2;
   otherwise the state is 4 when w2c_unreservedNeutralBlock finds no free neighbour, else 3. Returns the number of
   cities counted. groupParty and scoutParty are the 8-word arrays of the two callees' stack frames. */
int16_t w2c_dispatchNeutralExpeditionsBlock(W2cRandom *r, int16_t flag, uint8_t *reservations,
                                            int16_t *groupParty, int16_t *scoutParty, const uint8_t *side,
                                            const uint8_t *cityCount, const uint8_t *flag11a,
                                            const uint8_t *flag124, const uint8_t *flag128, uint8_t *ai,
                                            const uint8_t *cities, const uint8_t *links, const uint8_t *tiles,
                                            const uint8_t *classes, const uint8_t *armyCount, uint8_t *armies,
                                            uint8_t *lastTarget, uint8_t *lastCity, uint8_t **leader,
                                            const uint8_t *capable)
{
    int16_t counted = 0;
    uint8_t neighbours[6];
    uint16_t city = word16(cityCount, 0);
    while (city-- != 0) {
        uint8_t *phase = ai + (uint16_t)(0x56 + city);
        if ((int16_t)(int8_t)cities[(uint16_t)(city * 0x41 + 0x15)] != (int16_t)word16(side, 0))
            continue;
        if (flag != 0 && *phase != 1)
            continue;
        if (*phase == 1) {
            W2C_CALL(w2c_cityGarrisonCheckBlocks)((int16_t)city, 1);
            *phase = 3;
        }
        if (w2c_neutralNeighboursBlock((int16_t)city, neighbours, NULL, links, ai, cities, tiles, classes) == 0) {
            if (*phase == 3 || *phase == 2)
                *phase = 4;
            if (word16(flag128, 0) != 0 || *phase != 5 || W2C_CALL(w2c_gameTurnNumberBlocks)() > 5)
                continue;
        }
        counted++;
        W2C_SCRATCH_SAVE(saved, groupParty);
        int16_t sent = w2c_musterNeutralGroupBlock(r, (int16_t)city, reservations, groupParty, side, flag11a, flag124,
                                                   ai, cities, links, tiles, classes, armyCount, armies, lastTarget,
                                                   lastCity, leader);
        W2C_SCRATCH_RESTORE(saved, groupParty);
        if (sent != 0) {
            int16_t late = W2C_CALL(w2c_gameTurnNumberBlocks)() > 10 ? 1 : 0;
            w2c_musterNeutralSinglesBlock((int16_t)city, late, scoutParty, armies, armyCount, side, flag124, ai,
                                          cities, capable);
            *phase = 2;
        } else if (w2c_unreservedNeutralBlock((int16_t)city, reservations, links, ai, cities, tiles,
                                              classes) == 0xff) {
            *phase = 4;
        } else {
            *phase = 3;
        }
    }
    return counted;
}

/* The turn number halved towards zero, as 57ea:10a8 works it out (cdq, sub, sar). */
static int16_t halfTurn(int16_t turn)
{
    return (int16_t)((int16_t)(turn + (turn < 0 ? 1 : 0)) >> 1);
}

/* 1.02 57ea:10a8 (ai_try_move_to_nearby_city): looks for a city (last first) not of the current side, not the AI
   block's word +0x46, standing on a class 10 tile, within map distance 2 of (x, y), that 558d:0851 allows and
   whose AI byte +0x11e bit 0 is clear once 59bf:0b95 has cleared it where the map around allows. For that city
   it makes `army` the only member of a party (623c:0ae7 kind 4, flag 0x20) and takes 623c:15c5 of the city. The
   army needs that to reach 0x4b when its byte +4 is 0x1c or its signed byte +8 is above 3; otherwise 0x32 when
   the AI block's word +6 is below cities/10, else 0x28 or 0x4b by whether half the turn (at most 10) reaches
   the AI block's word +2. Then the flag 0x20 of its flag word (+0xc) is cleared, the party goes to the city
   (kind 1, flag 0x80) and the leader's stack marches (1a8b:0001). Returns 1 when it did, else 0. */
int16_t w2c_findScoutAssaultBlock(int16_t army, int16_t x, int16_t y, int16_t *party, uint8_t *armies,
                                  const uint8_t *cityCount, const uint8_t *cities, uint8_t *ai,
                                  const uint8_t *tiles, const uint8_t *classes, const uint8_t *side,
                                  uint8_t **leader)
{
    int16_t found = -1;
    uint16_t city = word16(cityCount, 0);
    while (city-- != 0) {
        const uint8_t *record = cities + (uint16_t)(city * 0x41);
        int16_t cityX = (int16_t)word16(record, 0), cityY = (int16_t)word16(record, 2);
        if (classes[tiles[(uint16_t)(cityY * 0xe0 + cityX * 2)]] != 0xa)
            continue;
        if ((int16_t)(int8_t)record[0x15] == (int16_t)word16(side, 0))
            continue;
        if (word16(ai, 0x46) == city)
            continue;
        if (w2c_mapDistance(cityX, cityY, x, y) > 2)
            continue;
        if (W2C_CALL(w2c_cityAttackAllowedBlocks)((int16_t)city) == 0)
            continue;
        if ((ai[(uint16_t)(city + 0x11e)] & 1) != 0)
            W2C_CALL(w2c_cityNoticeBlocks)((int16_t)city);
        if ((ai[(uint16_t)(city + 0x11e)] & 1) != 0)
            continue;
        found = (int16_t)city;
        break;
    }
    if (found == -1)
        return 0;
    for (int16_t i = 7; i >= 0; i--)
        party[i] = -1;
    party[0] = army;
    W2C_CALL(w2c_issueCityOrderBlocks)(party, 4, 0, 0x20);
    const uint8_t *target = cities + (uint16_t)(found * 0x41);
    int16_t safety = W2C_CALL(w2c_attackedPercentBlocks)((int16_t)word16(target, 0), (int16_t)word16(target, 2));
    uint8_t *record = armyAt(armies, (uint16_t)army);
    int16_t needed;
    if (record[4] == 0x1c || (int8_t)record[8] > 3) {
        needed = 0x4b;
    } else if ((int16_t)word16(ai, 6) < (int16_t)((int16_t)word16(cityCount, 0) / 10)) {
        needed = 0x32;
    } else {
        int16_t half = halfTurn(W2C_CALL(w2c_gameTurnNumberBlocks)());
        if (half > 10)
            half = 10;
        else
            half = halfTurn(W2C_CALL(w2c_gameTurnNumberBlocks)());
        needed = half < (int16_t)word16(ai, 2) ? 0x4b : 0x28;
    }
    if (safety < needed)
        return 0;
    for (int16_t i = 7; i >= 0; i--)
        party[i] = -1;
    party[0] = army;
    put16(record, 0xc, (uint16_t)(word16(record, 0xc) & 0xffdf));
    W2C_CALL(w2c_issueCityOrderBlocks)(party, 1, found, 0x80);
    W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)leaderWord(leader, 0x12),
                                           (int16_t)leaderWord(leader, 0x14), 0);
    return 1;
}

/* 1.02 57ea:12eb (ai_try_visit_site): sends `army` to the site on tile (x, y). 6087:056d finds the site and its
   type (w2c_siteAtTileUnlessFlagged); it is refused when none, when the army's flag word (+0xc) has 0x1000, when
   a type 1 site's rank value (6087:063c) hits the army's flag word, when the army is not type 0x1c and the site
   not type 1, or when the tile's flag nibble (byte +1 of its map word) is neither 0xf nor the current side. The
   army becomes the only member of a party (623c:0ae7 kind 4), the leader's target (+0x12, +0x14) becomes
   (x, y) and its stack marches (1a8b:0001); a result of 1 is a refusal. An army that is not there yet gets the
   rank bits (type 1 with 0x1000 set) and 0x40 in its flag word. One that is there becomes the leader
   (ds:0x5e62) and visits: type 0x1c armies 5ad0:15c3 (army, site), others 6536:0000; at a type 5 site every
   own idle army there whose type has a nonzero entry in the table ds:0x45c8 (6 bytes each) gets flag 0x20.
   Either way it ends with flag 0x20 set, byte +0xe's high nibble kept, byte +0xf's low bit kept and its
   words +0x12 and +0x14 -1. Returns 1, or 0 on a refusal. */
int16_t w2c_scoutVisitSiteBlock(int16_t army, int16_t x, int16_t y, int16_t *party, uint8_t *armies,
                                const uint8_t *map, const uint8_t *classes, const uint8_t *siteCount,
                                const uint8_t *siteRecords, const uint8_t *rankValues, const uint8_t *side,
                                const uint8_t *armyCount, const uint8_t *capable, uint8_t **leader)
{
    int16_t siteType;
    uint8_t *record = armyAt(armies, (uint16_t)army);
    int16_t site = w2c_siteAtTileUnlessFlagged(x, y, &siteType, classes, map, siteCount, siteRecords);
    if (site == -1 || (word16(record, 0xc) & 0x1000) != 0)
        return 0;
    if (siteType == 1 &&
        (word16(record, 0xc) & (uint16_t)w2c_siteRankValue(site, siteCount, siteRecords + 0x18, rankValues)) != 0)
        return 0;
    if (record[4] != 0x1c && siteType != 1)
        return 0;
    uint16_t flags = map[(uint16_t)(y * 0xe0 + x * 2 + 1)] & 0xf;
    if (flags != 0xf && word16(side, 0) != flags)
        return 0;
    for (int16_t i = 7; i >= 0; i--)
        party[i] = -1;
    party[0] = army;
    W2C_CALL(w2c_issueCityOrderBlocks)(party, 4, 0, 0);
    put16(*leader, 0x12, (uint16_t)x);
    put16(*leader, 0x14, (uint16_t)y);
    if (W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)leaderWord(leader, 0x12),
                                               (int16_t)leaderWord(leader, 0x14), 0) == 1)
        return 0;
    if ((int16_t)word16(record, 0) == x && (int16_t)word16(record, 2) == y) {
        *leader = record;
        if (record[4] == 0x1c)
            W2C_CALL(w2c_visitRuinAfterMarchBlocks)(army, site);
        else
            W2C_CALL(w2c_siteSearchBlocks)();
        if (siteType == 5) {
            uint16_t index = word16(armyCount, 0);
            while (index-- != 0) {
                uint8_t *other = armyAt(armies, index);
                if (other[5] != side[0] || (other[0xe] & 0xf) != 0 ||
                    capable[(uint16_t)((int8_t)other[4] * 6)] == 0 ||
                    (int16_t)word16(other, 0) != x || (int16_t)word16(other, 2) != y)
                    continue;
                put16(other, 0xc, (uint16_t)(word16(other, 0xc) | 0x20));
            }
        }
    } else {
        if (siteType == 1 && (word16(record, 0xc) & 0x1000) != 0)
            put16(record, 0xc, (uint16_t)(word16(record, 0xc) |
                                          (uint16_t)w2c_siteRankValue(site, siteCount, siteRecords + 0x18,
                                                                      rankValues)));
        put16(record, 0xc, (uint16_t)(word16(record, 0xc) | 0x40));
    }
    put16(record, 0xc, (uint16_t)(word16(record, 0xc) | 0x20));
    record[0xe] &= 0xf0;
    record[0xf] &= 1;
    put16(record, 0x14, 0xffff);
    put16(record, 0x12, 0xffff);
    return 1;
}
