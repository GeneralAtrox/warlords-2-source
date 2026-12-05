#include "pilot_aa5.h"
#include <stdio.h>

W2C_CALLEE_HOOK(int16_t, w2c_nearestArmyDistanceBlocksaa5, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_stackMovementModeBlocksaa5, (void))

/* The debug messages the hero routines write with sprintf (format at ds:0x4125, text buffer ds:0x5c88) and show
   with 623c:170c (which draws only for side type 0, never the computer) have no effect on play. Only the
   text buffer, which the checker compares, is written; the call that shows it is not rebuilt. */

static int16_t gameTurn(const uint8_t *turn)
{
    int16_t t = (int16_t)aa5Word(turn, 0);
    return t < 2 ? 1 : t;
}

/* 1.02 6087:1637 (FUN_6087_1637): 1 when site `site` (records of 31 bytes, x +0, y +2, type +0x18, rich word
   +0x1b; count at 3c04:0x80f) is near enough for army `army` to search: its map distance to the army is under
   2 * turn + 3 (2 * turn + 15 for a rich site), a visible army is near it (623c:16ae, the original), its map
   tile (word y * 0x70 + x, low byte) has terrain class 11 and the site is a temple (type 1) or its tile's
   high byte has bit 6 clear. */
int16_t w2c_computerCanSearchSiteBlock(int16_t site, int16_t army, const uint8_t *sites, const uint8_t *map,
                                       const uint8_t *classes, const uint8_t *turn)
{
    int16_t x = (int16_t)aa5Word(sites, AA5_SITE(site)), y = (int16_t)aa5Word(sites, (uint16_t)(AA5_SITE(site) + 2));
    const uint8_t *a = AA5_ARMY(map, army);
    int16_t distance = w2c_mapDistance(x, y, (int16_t)aa5Word(a, 0), (int16_t)aa5Word(a, 2));
    int16_t limit = (int16_t)(gameTurn(turn) * 2 + 3);
    uint16_t tile = (uint16_t)(y * 0xe0 + x * 2);

    if (aa5Word(sites, (uint16_t)(AA5_SITE(site) + 0x1b)) != 0)
        limit = (int16_t)(gameTurn(turn) * 2 + 0xf);
    if (distance < limit && W2C_CALL(w2c_visibleNearArmyBlocks)(x, y) != 0 && classes[map[tile]] == 0xb &&
        (sites[(uint16_t)(AA5_SITE(site) + 0x18)] == 1 || (map[(uint16_t)(tile + 1)] & 0x40) == 0))
        return 1;
    return 0;
}

/* 1.02 6087:0efc (ai_choose_target): the goal of hero slot `slot` from its targets (the 0x40-byte record: temple
   +0x30 / distance +0x32, site +0x34 / +0x36, city +0x38 / +0x3a, item +0x3c / +0x3e, -1 for none; the hero's
   own city, word +0xc + 2 * slot): each target scores 100 - distance + 1d20, the temple 1, site 3, enemy city 4
   and item 2 winning in turn when they beat the best so far; the city and item are looked at only when the hero
   is in no city or the city's AI byte (+0x182) is above 4. Returns 0 when there is none. */
int16_t w2c_chooseComputerHeroGoalBlock(W2cRandom *r, int16_t slot, const uint8_t *targets, const uint8_t *ai)
{
    int16_t goal = 0, best = 0, value, city;

    value = (int16_t)(100 - (int16_t)aa5Word(targets, 0x32) + W2C_ROLL(r, 1, 20, 0));
    if (aa5Word(targets, 0x30) != 0xffff) {
        goal = 1;
        best = value;
    }
    value = (int16_t)(100 - (int16_t)aa5Word(targets, 0x36) + W2C_ROLL(r, 1, 20, 0));
    if (aa5Word(targets, 0x34) != 0xffff && best < value) {
        goal = 3;
        best = value;
    }
    city = (int16_t)aa5Word(targets, (uint16_t)(0xc + slot * 2));
    if (city == -1 || ai[(uint16_t)(city + 0x182)] > 4) {
        value = (int16_t)(100 - (int16_t)aa5Word(targets, 0x3a) + W2C_ROLL(r, 1, 20, 0));
        if (aa5Word(targets, 0x38) != 0xffff && best < value) {
            goal = 4;
            best = value;
        }
        value = (int16_t)(100 - (int16_t)aa5Word(targets, 0x3e) + W2C_ROLL(r, 1, 20, 0));
        if (aa5Word(targets, 0x3c) != 0xffff && best < value)
            goal = 2;
    }
    return goal;
}

/* 1.02 6087:0fda (auto_str_legal_site_dist_current): fills the targets record's temple (+0x30, distance +0x32) and
   site (+0x34, +0x36) for hero slot `slot` (the hero army id is the word at 2 * slot; the other five slots are
   the other heroes). A site must pass 6087:1637 and lie within 5 (hero order 1) or 25 of the hero. A temple (type
   1) is taken as the temple when the current side has the flag 3c04:0x11e and no quest word (3c04:0x1103 + 12 *
   side) and it is closer than the limit and the best temple; otherwise it is skipped when the rank word of its
   site (6087:063c) shares a bit with the hero's flag word (+0xc). Any other site is skipped when another hero
   is already ordered to it (order 3, site number army byte +0xf >> 1). The nearest of the rest becomes the site. */
void w2c_findComputerRuinBlock(int16_t slot, uint8_t *targets, const uint8_t *side, const uint8_t *flag11e,
                               const uint8_t *quests, const uint8_t *sites, const uint8_t *map,
                               const uint8_t *classes, const uint8_t *turn, const uint8_t *ranks, char *text)
{
    int16_t hero = (int16_t)aa5Word(targets, (uint16_t)(slot * 2));
    int16_t site = -1, siteDistance = 100, temple = -1, templeDistance = 100, si;
    const uint8_t *h = AA5_ARMY(map, hero);
    int16_t limit = (h[0xe] & 0xf) == 1 ? 5 : 0x19;

    for (si = 0; (int16_t)aa5Word(sites, 0) > si; ++si) {
        int16_t x = (int16_t)aa5Word(sites, AA5_SITE(si)), y = (int16_t)aa5Word(sites, (uint16_t)(AA5_SITE(si) + 2));
        int taken = 0;
        int16_t distance;

        if (w2c_computerCanSearchSiteBlock(si, hero, sites, map, classes, turn) == 0)
            continue;
        distance = w2c_mapDistance(x, y, (int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2));
        if (sites[(uint16_t)(AA5_SITE(si) + 0x18)] == 1) {
            if (aa5Word(flag11e, 0) != 0 && aa5Word(quests, (uint16_t)(aa5Word(side, 0) * 12)) == 0 &&
                distance < limit && distance < templeDistance) {
                temple = si;
                templeDistance = distance;
            } else {
                uint16_t rank = (uint16_t)w2c_siteRankValue(si, sites, sites + 0x1a, ranks);
                if ((aa5Word(h, 0xc) & rank) != 0)
                    continue;
            }
        } else {
            for (int dx = 5; dx >= 0; --dx) {
                int16_t other;
                const uint8_t *o;
                if (dx == slot)
                    continue;
                other = (int16_t)aa5Word(targets, (uint16_t)(dx * 2));
                if (other == -1)
                    continue;
                o = AA5_ARMY(map, other);
                if ((o[0xe] & 0xf) == 3 && ((o[0xf] >> 1) & 0x7f) == si)
                    taken = 1;
            }
        }
        if (taken || distance > limit)
            continue;
        if (distance < siteDistance) {
            site = si;
            siteDistance = distance;
        }
        snprintf(text, 0x40, "Legal site %d, dist %d [%d] {current %d}", si, distance, limit, site);
    }
    aa5Put(targets, 0x30, (uint16_t)temple);
    aa5Put(targets, 0x32, (uint16_t)templeDistance);
    aa5Put(targets, 0x34, (uint16_t)site);
    aa5Put(targets, 0x36, (uint16_t)siteDistance);
}

/* 1.02 6087:1348 (auto_str_enemy_city_combat_dist): fills the targets record's enemy city (+0x38, distance +0x3a)
   for hero slot `slot`. The hero's stack (623c:13b2 on the hero's tile, its order and 12 moves) must exist; a
   city on terrain class 10, unflagged (AI byte +0x11e bit 0 clear), owned by a side the current side is at war
   with (relation bits 0..1 = 2) and within 20 of the hero, or the city the hero is ordered to (order 1, byte
   +0xf >> 1), is scored by its attack estimate (623c:15c5, the original), plus 20 for the ordered city; the score
   must reach 0x5f (stack under 3 armies) or 0x4b, and the highest score wins, then the nearest. */
void w2c_findHeroEnemyCityBlock(int16_t slot, uint8_t *targets, const uint8_t *side, const uint8_t *cities,
                                const uint8_t *classes, const uint8_t *relations, const uint8_t *ai, uint8_t *map,
                                const uint8_t *armyCount, uint8_t *state, uint8_t *twoMarked)
{
    int16_t hero = (int16_t)aa5Word(targets, (uint16_t)(slot * 2));
    int16_t best = -1, bestDistance = 0x14, bestScore = 0, ordered, count, threshold, di;
    const uint8_t *h = AA5_ARMY(map, hero);
    uint8_t list[16];

    aa5Put(targets, 0x3a, 0xffff);
    aa5Put(targets, 0x38, 0xffff);
    ordered = (h[0xe] & 0xf) == 1 ? (int16_t)((h[0xf] >> 1) & 0x7f) : -1;
    count = w2c_collectStackAtTileByOrder((int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2), list,
                                          (int16_t)((h[0xe] >> 4) & 7), (int16_t)(h[0xe] & 0xf), 0xc, side,
                                          armyCount, map + 0x8880, state, twoMarked);
    if (count == 0)
        return;
    threshold = count < 3 ? 0x5f : 0x4b;
    for (di = (int16_t)aa5Word(cities, 0); di != 0;) {
        uint16_t at;
        int16_t distance, score;
        --di;
        at = AA5_CITY(di);
        if (classes[map[(uint16_t)(aa5Word(cities, (uint16_t)(at + 2)) * 0xe0 + aa5Word(cities, at) * 2)]] != 0xa)
            continue;
        if (ai[(uint16_t)(0x11e + di)] & 1)
            continue;
        if (AA5_OWNER(cities, di) == 0xf)
            continue;
        if ((relations[(uint16_t)((uint16_t)(aa5Word(side, 0) << 3) + AA5_OWNER(cities, di))] & 3) != 2)
            continue;
        distance = w2c_mapDistance((int16_t)aa5Word(cities, at), (int16_t)aa5Word(cities, (uint16_t)(at + 2)),
                                   (int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2));
        if (distance > bestDistance && ordered != di)
            continue;
        score = W2C_CALL(w2c_estimateCityAttackBlocksaa5)((int16_t)aa5Word(cities, at),
                                                          (int16_t)aa5Word(cities, (uint16_t)(at + 2)));
        if (ordered == di)
            score = (int16_t)(score + 0x14);
        (void)w2c_mapDistance((int16_t)aa5Word(cities, at), (int16_t)aa5Word(cities, (uint16_t)(at + 2)),
                              (int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2));
        if (score < threshold)
            continue;
        if (score > bestScore || (score == bestScore && distance < bestDistance)) {
            bestDistance = distance;
            best = di;
            bestScore = score;
        }
    }
    aa5Put(targets, 0x38, (uint16_t)best);
    aa5Put(targets, 0x3a, (uint16_t)bestDistance);
}
