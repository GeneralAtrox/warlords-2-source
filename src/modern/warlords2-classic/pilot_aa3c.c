#include "pilot_aa3.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void set_word(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* The AI block (far pointer ds:0x40ee) holds one 0x5c-byte record per assault group, addressed here as
   `ai + group * 0x5c + field`: +0x24e the owner side (word), +0x250 the rally city, +0x25a six target cities
   (words, -1 empty) with their route costs at +0x272, +0x292 six staging cities. City state bytes run from
   +0x56 and busy flags from +0x11e (bit 0), both by city. Cities are 0x41-byte records from 3c04:0x157d with
   x +0, y +2 and the owner byte at +0x15. */
#define FIELD(group, at) ((uint16_t)((group) * 0x5c + (at)))
#define OWNER(city) ((int16_t)(int8_t)cities[(city) * 0x41 + 0x15])

/* 1.02 563e:02ed (FUN_563e_02ed): moves the group's rally to the nearest of the rally city's six neighbours that
   the current side owns and that no group is using already (distance via 1a8b:0acc); with none, cancels the
   group (563e:066d, flag 1) and returns 0, else 1. */
int16_t w2c_replaceAssaultRallyBlock(int16_t group, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                                     const uint8_t *table)
{
    int16_t best = -1, bestDistance = 1000;
    uint16_t rally = word16(ai, FIELD(group, 0x250));
    int16_t x = (int16_t)word16(cities, (uint16_t)(rally * 0x41)), y = (int16_t)word16(cities, (uint16_t)(rally * 0x41 + 2));
    uint8_t neighbours[6], costs[6];
    w2c_cityNeighbourListBlock((int16_t)rally, 0, neighbours, costs, table);
    for (int i = 5; i >= 0; --i) {
        uint16_t city = neighbours[i];
        if (city == 0xff || OWNER(city) != (int16_t)word16(side, 0))
            continue;
        if (W2C_CALL(w2c_assaultCityBusyBlocksaa3)((int16_t)city) != 0)
            continue;
        int16_t distance = W2C_CALL(w2c_mapDistanceBlocksaa3)((int16_t)word16(cities, (uint16_t)(city * 0x41)),
                                                              (int16_t)word16(cities, (uint16_t)(city * 0x41 + 2)), x, y);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = (int16_t)city;
        }
    }
    if (best == -1) {
        W2C_CALL(w2c_cancelAssaultBlocksaa3)(group, 1);
        return 0;
    }
    set_word(ai, FIELD(group, 0x250), (uint16_t)best);
    return 1;
}

/* 1.02 563e:041c (ai_assault_revalidate): drops targets that are the AI's avoid city (+0x46) or no longer owned by
   the group's owner, then adds the rally city's neighbours that owner holds, that are not busy (+0x11e bit 0) and
   are not targets yet, into an empty slot or over a costlier one. Returns the number of targets. */
int16_t w2c_revalidateAssaultBlock(int16_t group, const uint8_t *cities, uint8_t *ai, const uint8_t *table)
{
    int16_t count = 0;
    int16_t owner = (int16_t)word16(ai, FIELD(group, 0x24e));
    int16_t rally = (int16_t)word16(ai, FIELD(group, 0x250));
    uint8_t neighbours[6], costs[6];
    for (int slot = 0; slot < 6; ++slot) {
        int16_t city = (int16_t)word16(ai, FIELD(group, 0x25a + slot * 2));
        if (city == -1)
            continue;
        if (word16(ai, 0x46) == (uint16_t)city || OWNER(city) != owner)
            set_word(ai, FIELD(group, 0x25a + slot * 2), 0xffff);
        else
            ++count;
    }
    w2c_cityNeighbourListBlock(rally, 0, neighbours, costs, table);
    for (int i = 5; i >= 0; --i) {
        uint16_t city = neighbours[i];
        if (city == 0xff || OWNER(city) != owner || (ai[0x11e + city] & 1))
            continue;
        int unused = 1;
        for (int slot = 5; slot >= 0; --slot)
            if (word16(ai, FIELD(group, 0x25a + slot * 2)) == city)
                unused = 0;
        if (!unused)
            continue;
        ++count;
        int16_t chosen = -1, limit = 0;
        for (int slot = 5; slot >= 0; --slot) {
            if (word16(ai, FIELD(group, 0x25a + slot * 2)) == 0xffff) {
                chosen = (int16_t)slot;
                limit = -1;
                break;
            }
            int16_t cost = (int16_t)word16(ai, FIELD(group, 0x272 + slot * 2));
            if (cost > limit) {
                chosen = (int16_t)slot;
                limit = cost;
            }
        }
        if (chosen != -1 && (limit == -1 || costs[i] < limit)) {
            set_word(ai, FIELD(group, 0x25a + chosen * 2), city);
            set_word(ai, FIELD(group, 0x272 + chosen * 2), costs[i]);
        }
    }
    return count;
}

/* 1.02 563e:1579 (adjust_isolated_rally): when the group has exactly one target, adds that target's unbusy
   neighbours owned by the group's owner as further targets (first empty slot), and when the rally is not one of
   the current side's neighbours moves it to the first such neighbour no group uses. */
void w2c_adjustIsolatedRallyBlock(int16_t group, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                                  const uint8_t *table)
{
    int16_t targets = 0, rallyFound = 0, firstFree = -1, only = 0;
    uint16_t rally = word16(ai, FIELD(group, 0x250));
    int16_t owner = (int16_t)word16(ai, FIELD(group, 0x24e));
    uint8_t neighbours[6], costs[6];
    for (int slot = 0; slot < 6; ++slot)
        if (word16(ai, FIELD(group, 0x25a + slot * 2)) != 0xffff) {
            only = (int16_t)word16(ai, FIELD(group, 0x25a + slot * 2));
            ++targets;
        }
    if (targets != 1)
        return;
    w2c_cityNeighbourListBlock(only, 0, neighbours, costs, table);
    for (int i = 0; i < 6; ++i) {
        uint16_t city = neighbours[i];
        if (city == 0xff || (ai[0x11e + city] & 1))
            continue;
        if (OWNER(city) == owner) {
            for (int slot = 0; slot < 6; ++slot)
                if (word16(ai, FIELD(group, 0x25a + slot * 2)) == 0xffff) {
                    set_word(ai, FIELD(group, 0x25a + slot * 2), city);
                    break;
                }
        } else if (OWNER(city) == (int16_t)word16(side, 0)) {
            if (rally == city)
                rallyFound = 1;
            if (W2C_CALL(w2c_assaultCityBusyBlocksaa3)((int16_t)city) == 0 && firstFree == -1)
                firstFree = (int16_t)city;
        }
    }
    if (rallyFound == 0 && firstFree != -1)
        set_word(ai, FIELD(group, 0x250), (uint16_t)firstFree);
}

/* 1.02 563e:134c (update_ai_city_plan_after_capture): `city` has just been taken by the group. Returns 0 when it
   is the rally already. Otherwise garrisons it (5ca7:023f), removes it from the targets, counts how many of its
   neighbours and of the old rally's neighbours the owner holds with route cost under 10, 20, 30 and 50, adds
   the better one to the staging cities (+0x292) and makes it the new rally (city state 7, then assault_support
   563e:16fd); with no such neighbours at all it cancels the group (flag 3) and returns 0. */
int16_t w2c_trackAssaultCaptureBlock(int16_t group, int16_t city, const uint8_t *cities, uint8_t *ai,
                                     const uint8_t *table)
{
    int16_t cancel = 0, nearCity = 0, nearRally = 0;
    int16_t rally = (int16_t)word16(ai, FIELD(group, 0x250));
    int16_t owner = (int16_t)word16(ai, FIELD(group, 0x24e));
    uint8_t neighbours[6], costs[6];
    static const uint8_t limits[4] = {10, 20, 30, 50};
    if (rally == city)
        return 0;
    W2C_CALL(w2c_cityGarrisonBlocksaa3)(city, 1);
    for (int slot = 0; slot < 6; ++slot)
        if (word16(ai, FIELD(group, 0x25a + slot * 2)) == (uint16_t)city) {
            set_word(ai, FIELD(group, 0x25a + slot * 2), 0xffff);
            break;
        }
    w2c_cityNeighbourListBlock(city, 0, neighbours, costs, table);
    for (int i = 0; i < 6; ++i)
        if (neighbours[i] != 0xff && OWNER(neighbours[i]) == owner)
            for (int k = 0; k < 4; ++k)
                if (costs[i] < limits[k])
                    ++nearCity;
    w2c_cityNeighbourListBlock(rally, 0, neighbours, costs, table);
    for (int i = 0; i < 6; ++i)
        if (neighbours[i] != 0xff && OWNER(neighbours[i]) == owner)
            for (int k = 0; k < 4; ++k)
                if (costs[i] < limits[k])
                    ++nearRally;
    if (nearCity == 0 && nearRally == 0)
        cancel = 1;
    int16_t chosen = nearCity > nearRally ? city : rally;
    int present = 0;
    for (int slot = 0; slot < 6; ++slot)
        if (word16(ai, FIELD(group, 0x292 + slot * 2)) == (uint16_t)chosen) {
            present = 1;
            break;
        }
    if (!present)
        for (int slot = 0; slot < 6; ++slot)
            if (word16(ai, FIELD(group, 0x292 + slot * 2)) == 0xffff) {
                set_word(ai, FIELD(group, 0x292 + slot * 2), (uint16_t)chosen);
                break;
            }
    if (cancel) {
        W2C_CALL(w2c_cancelAssaultBlocksaa3)(group, 3);
        return 0;
    }
    set_word(ai, FIELD(group, 0x250), (uint16_t)chosen);
    ai[city + 0x56] = 7;
    W2C_CALL(w2c_assaultSupportBlocksaa3)(group);
    return 1;
}

/* 1.02 563e:16fd (move_spare_stacks_to_ai_base): for each staging city of the group (+0x292) other than the rally
   that the current side owns and that has no neighbour (cost under 25) belonging to someone else, garrisons it
   and collects the stack standing next to it (x + 1, y); a stack of more than three armies is listed for the
   rally city and sent on with the leader's (far pointer ds:0x5e62) words +0x12 and +0x14. `list` is the
   original's 16-byte stack local (the checker declares it at its stack address). */
void w2c_assaultSupportBlock(int16_t group, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                             const uint8_t *table, uint8_t **leader, uint8_t *list)
{
    int16_t rally = (int16_t)word16(ai, FIELD(group, 0x250));
    int16_t value = (int16_t)word16(ai, FIELD(group, 0x2a4));
    uint8_t neighbours[6], costs[6];
    for (int slot = 0; slot < 6; ++slot) {
        uint16_t staging = word16(ai, FIELD(group, 0x292 + slot * 2));
        if (staging == 0xffff || staging == (uint16_t)rally || OWNER(staging) != (int16_t)word16(side, 0))
            continue;
        int16_t others = 0;
        w2c_cityNeighbourListBlock((int16_t)staging, 0, neighbours, costs, table);
        for (int i = 5; i >= 0; --i) {
            uint16_t city = neighbours[i];
            if (city == 0xff || cities[city * 0x41 + 0x15] == 0x0f || OWNER(city) == (int16_t)word16(side, 0))
                continue;
            if (costs[i] < 0x19)
                ++others;
        }
        if (others != 0)
            continue;
        W2C_CALL(w2c_cityGarrisonBlocksaa3)((int16_t)staging, 1);
        int16_t count = W2C_CALL(w2c_collectStackBlocksaa3)((int16_t)(word16(cities, (uint16_t)(staging * 0x41)) + 1),
                                                           (int16_t)word16(cities, (uint16_t)(staging * 0x41 + 2)), list, 0, 0, value);
        if (count > 3) {
            W2C_CALL(w2c_listStackBlocksaa3)(list, 1, rally, 0);
            W2C_CALL(w2c_moveStackToBlocksaa3)((int16_t)word16(*leader, 0x12), (int16_t)word16(*leader, 0x14), 0);
        }
    }
}
