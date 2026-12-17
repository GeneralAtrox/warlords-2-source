#include "pilot_aa3q.h"
#include "image_bridge.h"
#include "quests.h"
#include <string.h>

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void set_word(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

static int16_t abs16(int16_t value)
{
    return (int16_t)(value < 0 ? (uint16_t)-(uint16_t)value : (uint16_t)value);
}

/* item_reserved (66d4:08f4) takes the item's 0x1e bytes by value (copied from 3c04:0xce9 + item * 0x1d). */
static int16_t item_reserved(const uint8_t *items, int16_t item)
{
    const uint8_t *r = items + (uint16_t)(item * 0x1d);
    return W2C_CALL(w2c_itemReservedBlocksaa3q)(
        (int16_t)word16(r, 0), (int16_t)word16(r, 2), (int16_t)word16(r, 4), (int16_t)word16(r, 6),
        (int16_t)word16(r, 8), (int16_t)word16(r, 10), (int16_t)word16(r, 12), (int16_t)word16(r, 14),
        (int16_t)word16(r, 16), (int16_t)word16(r, 18), (int16_t)word16(r, 20), (int16_t)word16(r, 22),
        (int16_t)word16(r, 24), (int16_t)word16(r, 26), (int16_t)word16(r, 28));
}

/* One pass over the 22 items: each item's place is asked (66d4:0b36 leaves x, y alone for an item nowhere); an
   unreserved item whose place is within `reach` of the hero on both axes counts. With pick 0 only items lying in a
   site (location 2) count and the count is returned; otherwise any placed item (location not 0) counts and the
   index of the pick-th is returned (22 when there is none). */
static int16_t scan_items(int16_t reachCode, int16_t pick, const uint8_t *items, const uint8_t *hero, int16_t *x,
                          int16_t *y)
{
    int16_t count = 0, i;
    for (i = 0; i < 0x16; ++i) {
        int16_t reach = reachCode ? 0x1e : 0x32;
        W2C_CALL(w2c_itemPlaceBlocksaa3q)(i, x, y);
        uint8_t location = items[(uint16_t)(i * 0x1d + 0x16)];
        if (pick == 0 ? location != 2 : location == 0)
            continue;
        if (item_reserved(items, i) != 0)
            continue;
        if (abs16((int16_t)(word16(hero, 0) - (uint16_t)*x)) < reach &&
            abs16((int16_t)(word16(hero, 2) - (uint16_t)*y)) < reach) {
            ++count;
            if (pick != 0 && count == pick)
                return i;
        }
    }
    return pick != 0 ? i : count;
}

static int is_enemy_hero(const uint8_t *armies, int16_t i, int16_t current)
{
    const uint8_t *r = armies + (uint16_t)(i * 0x16);
    return r[4] == 0x1c && (int16_t)(int8_t)r[5] != current;
}

/* The city quests roll a city (dice over the count at 3c04:0x157b) up to 200 times: it must not be ours, must still
   be a city square (tile byte at tiles + y * 0xe0 + x * 2 indexes the class table, class 10) and must lie within
   `reach` (map_distance, 1a8b:0acc) unless 100 rolls were spent. Returns the city, or -1 after 200 rolls. */
static int16_t roll_city(int16_t reach, int16_t current, const uint8_t *hero, const uint8_t *ncities,
                         const uint8_t *cities, const uint8_t *tiles, const uint8_t *classes)
{
    int16_t found = 0, n, city = 0;
    for (n = 0; !found && n < 200; ++n) {
        city = W2C_CALL(w2c_diceBlocksaa3q)(1, (int16_t)word16(ncities, 0), -1);
        const uint8_t *c = cities + (uint16_t)(city * 0x41);
        if ((int16_t)(int8_t)c[0x15] == current)
            continue;
        int16_t cx = (int16_t)word16(c, 0), cy = (int16_t)word16(c, 2);
        if (classes[tiles[(uint16_t)(cy * 0xe0 + cx * 2)]] != 10)
            continue;
        int16_t distance = W2C_CALL(w2c_mapDistanceBlocksaa3q)((int16_t)word16(hero, 0), (int16_t)word16(hero, 2),
                                                               cx, cy);
        if (distance <= reach || n >= 100)
            found = 1;
    }
    return n >= 200 ? -1 : city;
}

/* 1.02 4976:0d7a (quest_assign): gives the current side (word 3c04:0x110) a quest for the hero whose army record the
   far pointer ds:0x5e5e names. The quest record is 0xc bytes per side from 3c04:0x1103: +0 active, +2 type, +4 hero
   (army index from 1b62:0044), +6 target, +8 goal, +0xa progress. A history note (6d51:1244) names the hero first.
   Then, until a quest sticks: the type is rolled (not urgent: word table ds:0xa0 indexed by dice(1,10,-1); urgent:
   occupy or, on a 0 from dice(1,5,-1), raze, then armies, then gold), the record is marked active with the hero
   and type, and the jump table at cs:0x1512 runs: 0 hero (an enemy hero, army type 0x1c, picked by dice from the
   top of the army list), 1 item (a placed item near the hero, revealed to the side with its site), 2 unit type
   (random_magical_type, 5 tries, someone else's army of that type on the map), 3 armies (an active enemy side,
   goal dice(1,12,10)), 4 occupy / 5 raze (roll_city), 6 gold (goal dice(3,300,500)); a type above 6 ends at once.
   Types 3, 4 and 5 are refused while word 3c04:0x15b is set. */
void w2c_assignTempleQuestBlock(const uint8_t *rules, const uint8_t *relations, W2cRandom *random,
                                int16_t urgent, const uint8_t *side, uint8_t *quests, const uint8_t *hero,
                                const uint8_t *names, const uint8_t *choices, const uint8_t *count,
                                const uint8_t *armies, const uint8_t *items, uint8_t *sites, const uint8_t *ended,
                                const uint8_t *active, const uint8_t *ncities, const uint8_t *cities,
                                const uint8_t *tiles, const uint8_t *classes)
{
    int16_t current = (int16_t)word16(side, 0);
    uint16_t q = (uint16_t)(current * 0xc);
    int16_t attempt = 0, type = 0, x = 0, y = 0;
    /* 4ad2:0d97 adds a razing option, an army quota and ranked occupation targets. */
    int can_raze = !rules || word16(rules, 0) != 0;
    W2cAiImage *g = NULL;
    if (rules) {
        g = w2c_bridgeAiReset();
        g->b->rules.edition = W2C_CLASSIC_111;
        g->ai.random = random;
        g->nw.diplomacy_enabled = (int16_t)word16(rules, 8);
        memcpy(g->b->diplomacy, relations, 64);
        memcpy(g->b->classes, classes, 256);
        w2c_bridgeArmiesIn(g->b, (int16_t)word16(count, 0), armies);
        w2c_bridgeAiCitiesRaw(g, cities, word16(ncities, 0));
        w2c_bridgeAiCityTiles(g, tiles);
    }
    W2C_CALL(w2c_questHistoryBlocksaa3q)(current, 3, 0L, names + (int16_t)(int8_t)hero[10] * 0x14);
    for (;;) {
        ++attempt;
        int16_t heroIndex = W2C_CALL(w2c_armyIndexBlocksaa3q)(hero);
        if (urgent == 0)
            type = (int16_t)word16(choices, (uint16_t)(W2C_CALL(w2c_diceBlocksaa3q)(1, rules ? 11 : 10, -1) * 2));
        else if (attempt == 1)
            type = W2C_CALL(w2c_diceBlocksaa3q)(1, 5, -1) != 0 || !can_raze ? 4 : 5;
        else if (attempt == 2)
            type = 3;
        else if (attempt == 3)
            type = 6;
        set_word(quests, q, 1);
        set_word(quests, (uint16_t)(q + 4), (uint16_t)heroIndex);
        set_word(quests, (uint16_t)(q + 2), (uint16_t)type);
        if ((uint16_t)type > 6)
            return;
        if (type == 0) {
            int16_t n = 0, i = (int16_t)word16(count, 0);
            while (i-- != 0)
                if (is_enemy_hero(armies, i, current))
                    ++n;
            if (n <= 0)
                continue;
            int16_t pick = W2C_CALL(w2c_diceBlocksaa3q)(1, n, 0);
            n = 0;
            i = (int16_t)word16(count, 0);
            while (i-- != 0)
                if (is_enemy_hero(armies, i, current) && ++n == pick)
                    break;
            set_word(quests, (uint16_t)(q + 6), (uint16_t)i);
            return;
        }
        if (type == 1) {
            int16_t n = scan_items(urgent, 0, items, hero, &x, &y);
            if (n <= 0)
                continue;
            int16_t pick = W2C_CALL(w2c_diceBlocksaa3q)(1, n, 0);
            int16_t item = scan_items(urgent, pick, items, hero, &x, &y);
            set_word(quests, (uint16_t)(q + 6), (uint16_t)item);
            W2C_CALL(w2c_itemPlaceBlocksaa3q)(item, &x, &y);
            W2C_CALL(w2c_revealQuestSiteBlocksaa3q)(current, x, y);
            int16_t site = W2C_CALL(w2c_siteAtBlocksaa3q)(x, y);
            if (site >= 0) {
                uint16_t at = (uint16_t)(site * 0x1f + 0x1d);
                set_word(sites, at, (uint16_t)(word16(sites, at) | (uint16_t)(1U << (current & 0x1f))));
                W2C_CALL(w2c_redrawSiteTileBlocksaa3q)(1, x, y);
            }
            W2C_CALL(w2c_updateSiteTilesBlocksaa3q)(current);
            return;
        }
        if (type == 2) {
            int16_t found = 0, tries = 0, wanted = 0;
            while (tries < 5 && !found) {
                wanted = W2C_CALL(w2c_randomMagicalTypeBlocksaa3q)();
                int16_t i = (int16_t)word16(count, 0);
                while (i-- != 0) {
                    const uint8_t *r = armies + (uint16_t)(i * 0x16);
                    if ((int16_t)(int8_t)r[4] == wanted && (int16_t)(int8_t)r[5] != current &&
                        (int16_t)word16(r, 0) >= 0 && (int16_t)word16(r, 2) >= 0) {
                        found = 1;
                        break;
                    }
                }
                ++tries;
            }
            if (!found)
                continue;
            set_word(quests, (uint16_t)(q + 6), (uint16_t)wanted);
            return;
        }
        if (type == 3) {
            if (word16(ended, 0) != 0)
                continue;
            int16_t found = 0, n, enemy = 0;
            for (n = 0; !found && n < 200; ++n) {
                enemy = W2C_CALL(w2c_diceBlocksaa3q)(1, 8, -1);
                if (current != enemy && word16(active, (uint16_t)(enemy * 2)) != 0)
                    found = 1;
            }
            if (n >= 200)
                continue;
            int16_t goal = W2C_CALL(w2c_diceBlocksaa3q)(1, 12, 10);
            if (g && w2c_questArmyCount(&g->b->world, enemy) < goal)
                continue;
            set_word(quests, (uint16_t)(q + 6), (uint16_t)enemy);
            set_word(quests, (uint16_t)(q + 8), (uint16_t)goal);
            set_word(quests, (uint16_t)(q + 10), 0);
            return;
        }
        if (type == 4 || type == 5) {
            if (word16(ended, 0) != 0)
                continue;
            int16_t reach = type == 5 ? 0x3c : urgent ? 0x28 : 0x3c;
            if (type == 5 && !can_raze)
                continue;
            W2cPoint origin = {(int16_t)word16(hero, 0), (int16_t)word16(hero, 2)};
            int16_t city = g ? (int16_t)w2c_selectQuestCity(&g->b->turn, current, origin, urgent, (W2cQuestType)type)
                             : roll_city(reach, current, hero, ncities, cities, tiles, classes);
            if (city < 0)
                continue;
            set_word(quests, (uint16_t)(q + 6), (uint16_t)city);
            return;
        }
        set_word(quests, (uint16_t)(q + 6), 0);
        set_word(quests, (uint16_t)(q + 10), 0);
        set_word(quests, (uint16_t)(q + 8), (uint16_t)W2C_CALL(w2c_diceBlocksaa3q)(3, 300, 500));
        return;
    }
}
