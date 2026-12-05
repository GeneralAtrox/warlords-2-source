#include "pilot_x3.h"

#include "pilot_r.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Offset of assault plan `index` in the AI block: records are 0x5c bytes. */
static uint16_t planAt(int16_t index)
{
    return (uint16_t)(index * 0x5c);
}

/* A city's owner byte, sign-extended the way the original's cbw does. */
static int16_t cityOwner(const uint8_t *cities, uint16_t city)
{
    return (int16_t)(int8_t)cities[(uint16_t)(city * 0x41 + 0x15)];
}

/* 1.02 5f19:08ba (reset_ai_target_record): empties assault plan `index` of the AI block (far pointer ds:0x40ee):
   active word +0x24c = 0, opponent +0x24e and target +0x250 = -1, flags +0x2a4 and +0x2a6 = 0, and the four-word
   donor list at +0x252 and +0x28a, and the six-word lists at +0x25a, +0x272, +0x27e and +0x292, all -1. */
void w2c_clearAssaultPlanBlock(uint8_t *ai, int16_t index)
{
    uint16_t plan = planAt(index);
    put16(ai, (uint16_t)(plan + 0x24c), 0);
    put16(ai, (uint16_t)(plan + 0x24e), 0xffff);
    put16(ai, (uint16_t)(plan + 0x250), 0xffff);
    put16(ai, (uint16_t)(plan + 0x2a6), 0);
    put16(ai, (uint16_t)(plan + 0x2a4), 0);
    for (uint16_t i = 4; i-- != 0;)
        put16(ai, (uint16_t)(plan + 0x252 + i * 2), 0xffff);
    for (uint16_t i = 6; i-- != 0;) {
        put16(ai, (uint16_t)(plan + 0x27e + i * 2), 0xffff);
        put16(ai, (uint16_t)(plan + 0x272 + i * 2), 0xffff);
        put16(ai, (uint16_t)(plan + 0x292 + i * 2), 0xffff);
        put16(ai, (uint16_t)(plan + 0x25a + i * 2), 0xffff);
    }
    for (uint16_t i = 4; i-- != 0;)
        put16(ai, (uint16_t)(plan + 0x28a + i * 2), 0xffff);
}

/* 1.02 5f19:083e (clear_city_assignments): for every active plan (word +0x24c nonzero, the count in word +0x24a,
   last first) whose four-word list at +0x252 holds `city`, sets that slot to -1 and clears word +0x31 of the city's
   65-byte record (cities block ds 3c04:0x157d), the production vector that fed the plan. */
void w2c_releaseRallyDonorsBlock(const uint8_t *ai, uint8_t *cities, int16_t city)
{
    uint16_t count = word16(ai, 0x24a);
    while (count != 0) {
        uint16_t plan = planAt((int16_t)--count);
        if (word16(ai, (uint16_t)(plan + 0x24c)) == 0)
            continue;
        for (uint16_t slot = 4; slot-- != 0;) {
            uint16_t at = (uint16_t)(plan + 0x252 + slot * 2);
            if (word16(ai, at) != (uint16_t)city)
                continue;
            put16((uint8_t *)ai, at, 0xffff);
            put16(cities, (uint16_t)(city * 0x41 + 0x31), 0);
        }
    }
}

/* 1.02 5f19:06a0 (roll_assault_policy): sets the policy flags (word +0x2a6 of plan `index`) for the current side
   (word 3c04:0x110): the base is ai word +2 times word +0x2c, plus word +0x2e for a side whose level (3c04:0xd0) is
   0, else +0x30, +0x32 or +0x34 for personality (3c04:0xc0) 2, 1 or 0. Flag 1 comes when 1d1000 is below word +0x26
   plus the base; failing that, a side with under 100 gold (words at 3c04:0x185, 20 bytes apart) adds word +0x36,
   and flag 2 is rolled against +0x28, otherwise flag 4 against +0x2a. A zero chance word skips its roll. */
void w2c_rollAssaultPolicyBlock(W2cRandom *r, int16_t index, const uint8_t *side, const uint8_t *personality,
                                 const uint8_t *levels, const uint8_t *sides, uint8_t *ai)
{
    uint16_t current = word16(side, 0);
    int16_t kind = (int16_t)word16(personality, (uint16_t)(current * 2));
    uint16_t base = (uint16_t)((int16_t)word16(ai, 2) * (int16_t)word16(ai, 0x2c));
    uint16_t flags = (uint16_t)(planAt(index) + 0x2a6);

    if (word16(levels, (uint16_t)(current * 2)) == 0)
        base = (uint16_t)(base + word16(ai, 0x2e));
    else if (kind == 2)
        base = (uint16_t)(base + word16(ai, 0x30));
    else if (kind == 1)
        base = (uint16_t)(base + word16(ai, 0x32));
    else if (kind == 0)
        base = (uint16_t)(base + word16(ai, 0x34));
    put16(ai, flags, 0);
    if (word16(ai, 0x26) != 0) {
        int16_t roll = W2C_ROLL(r, 1, 1000, 0);
        if (roll < (int16_t)(word16(ai, 0x26) + base)) {
            put16(ai, flags, (uint16_t)(word16(ai, flags) | 1));
            return;
        }
    }
    if ((int16_t)word16(sides, (uint16_t)(current * 0x14)) < 0x64)
        base = (uint16_t)(base + word16(ai, 0x36));
    if (word16(ai, 0x28) != 0) {
        int16_t roll = W2C_ROLL(r, 1, 1000, 0);
        if (roll < (int16_t)(word16(ai, 0x28) + base)) {
            put16(ai, flags, (uint16_t)(word16(ai, flags) | 2));
            return;
        }
    }
    if (word16(ai, 0x2a) != 0) {
        int16_t roll = W2C_ROLL(r, 1, 1000, 0);
        if (roll < (int16_t)(word16(ai, 0x2a) + base))
            put16(ai, flags, (uint16_t)(word16(ai, flags) | 4));
    }
}

/* 1.02 5f19:03ff (select_assault_objectives): picks up to six cities owned by `owner` (owner byte +0x15 of the 65-byte
   city records at 3c04:0x157d, count word 3c04:0x157b), skipping those whose AI flag byte (ai +0x11e + city) has
   bit 0 and those the cost table (far pointer ds:0x4102: words +0 mark a city eligible, +0xc8 hold its cost)
   leaves out. Each round takes the cheapest (costs under 10000, the highest-numbered city on a tie), writes it and its cost
   to objectives[n] and costs[n], and drops it from the table. With nothing chosen at all, `rally` itself is the
   one objective, at cost 100, unless the byte at ai +0x11d has bit 0 (the original reads it off the end of the
   scan). Returns the number chosen. */
int16_t w2c_selectAssaultObjectivesBlock(int16_t rally, int16_t owner, uint8_t *objectives, uint8_t *costs,
                                         const uint8_t *cityCount, const uint8_t *cities, const uint8_t *ai,
                                         uint8_t *table)
{
    int16_t chosen = 0;
    uint16_t last = 0;
    for (uint16_t n = 0; (int16_t)n < 6; n++) {
        int16_t best = 0x2710;
        int16_t pick = -1;
        uint16_t city = word16(cityCount, 0);
        for (;;) {
            uint16_t was = city--;
            if (was == 0)
                break;
            if (cityOwner(cities, city) != owner || (ai[(uint16_t)(0x11e + city)] & 1) != 0)
                continue;
            if (word16(table, (uint16_t)(city * 2)) == 0)
                continue;
            int16_t cost = (int16_t)word16(table, (uint16_t)(city * 2 + 0xc8));
            if (cost < best) {
                best = cost;
                pick = (int16_t)city;
            }
        }
        last = city;
        if (pick == -1)
            break;
        put16(objectives, (uint16_t)(n * 2), (uint16_t)pick);
        put16(costs, (uint16_t)(n * 2), (uint16_t)best);
        put16(table, (uint16_t)(pick * 2), 0);
        chosen++;
    }
    if (chosen == 0 && (ai[(uint16_t)(0x11e + last)] & 1) == 0) {
        put16(objectives, 0, (uint16_t)rally);
        put16(costs, 0, 100);
        chosen++;
    }
    return chosen;
}

/* Does the AI kind byte (ai +0x56 + city) of `city` appear in the word list at `list`, which ends with -1? */
static int kindInList(const uint8_t *ai, uint16_t city, const uint8_t *list)
{
    int found = 0;
    for (uint16_t i = 0; word16(list, (uint16_t)(i * 2)) != 0xffff; i++) {
        if (ai[(uint16_t)(0x56 + city)] == word16(list, (uint16_t)(i * 2)))
            found = 1;
    }
    return found;
}

/* 1.02 5f19:01bb (choose_assault_rally): picks the current side's staging city for an assault on `opponent` and fills
   objectives[] (words, six, -1 first) with target cities and costs[] with their costs. `slot` is not used. A
   0x258-byte work table is made (handle ds:0x4106, locked into the far pointer ds:0x4102) and released at the end;
   if it cannot be made the answer is -1. The opponent's stronghold (5f19:04d2, an original callee) is the first
   target; 5f19:058a fills the table's cost words from it. The current side's cities (owner byte +0x15 of the 65-byte
   records at 3c04:0x157d, count at 0x157b, side word 3c04:0x110) whose AI kind (ai +0x56 + city) is in the word list
   at ds:0x940 (-1 ended) and that the table marks reachable (word +0) are searched for the cheapest cost (words
   +0xc8, under 10000, the last city of a tie); that city's own costs from 058a (against the opponent) feed
   select_assault_objectives, and the city is the answer when it chose any objective. With no such city, and a stronghold
   whose AI flag byte (ai +0x11e) has bit 0 clear, the nearest (map_distance on the records' words +0 and +2) of the
   side's cities whose kind is in the list at ds:0x94c is the answer, with the stronghold as the only objective at
   cost 100. `kinds` is the block at ds:0x940 holding both lists, the second at +0xc. */
int16_t w2c_chooseAssaultRallyBlock(int16_t slot, int16_t opponent, uint8_t *objectives, uint8_t *costs,
                                    uint8_t **handle, uint8_t **table, const uint8_t *side,
                                    const uint8_t *cityCount, const uint8_t *cities, const uint8_t *ai,
                                    const uint8_t *kinds)
{
    int16_t result = -1;
    (void)slot;
    for (uint16_t i = 6; i-- != 0;) {
        put16(costs, (uint16_t)(i * 2), 0xffff);
        put16(objectives, (uint16_t)(i * 2), 0xffff);
    }
    *handle = w2c_blockAlloc(0x258);
    if (*handle == NULL)
        return -1;
    *table = *handle;
    int16_t stronghold = W2C_CALL(w2c_pickAssaultStrongholdBlocks)(opponent);
    if (stronghold != -1) {
        uint16_t current = word16(side, 0);
        int16_t best = 0x2710;
        W2C_CALL(w2c_costMapFromCityBlocks)(stronghold, (int16_t)current);
        for (uint16_t city = word16(cityCount, 0); city != 0;) {
            city--;
            if (cityOwner(cities, city) != (int16_t)current || !kindInList(ai, city, kinds))
                continue;
            if (word16(*table, (uint16_t)(city * 2)) == 0)
                continue;
            int16_t cost = (int16_t)word16(*table, (uint16_t)(city * 2 + 0xc8));
            if (cost < best) {
                best = cost;
                result = (int16_t)city;
            }
        }
        if (result != -1) {
            W2C_CALL(w2c_costMapFromCityBlocks)(result, opponent);
            if (w2c_selectAssaultObjectivesBlock(stronghold, opponent, objectives, costs, cityCount, cities, ai,
                                                 *table) == 0)
                result = -1;
        } else if ((ai[(uint16_t)(0x11e + stronghold)] & 1) == 0) {
            best = 0x2710;
            const uint8_t *target = cities + (uint16_t)(stronghold * 0x41);
            for (uint16_t city = word16(cityCount, 0); city != 0;) {
                city--;
                if (cityOwner(cities, city) != (int16_t)current || !kindInList(ai, city, kinds + 0xc))
                    continue;
                const uint8_t *from = cities + (uint16_t)(city * 0x41);
                int16_t distance = w2c_mapDistance((int16_t)word16(from, 0), (int16_t)word16(from, 2),
                                                   (int16_t)word16(target, 0), (int16_t)word16(target, 2));
                if (distance < best) {
                    result = (int16_t)city;
                    best = distance;
                }
            }
            if (result != -1) {
                put16(objectives, 0, (uint16_t)stronghold);
                put16(costs, 0, 100);
            }
        }
    }
    w2c_blockFree(*handle);
    return result;
}
