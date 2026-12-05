#include "pilot_x5.h"

#include "pilot_p.h"
#include "pilot_r.h"
#include "pilot_xh.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* A far army pointer kept in a block as its offset word then segment word: the army record sits at
   armies + (offset - 0x8880). */
static uint16_t armyOffset(const uint8_t *pointer)
{
    return (uint16_t)(word16(pointer, 0) - 0x8880);
}

static int isSet(const uint8_t *slot)
{
    return word16(slot, 0) != 0 || word16(slot, 2) != 0;
}

/* 1.02 5ad0:05ff (ai_reassess_stack_city_target): the selected stack's leader (state +0x64, the block at ds:0x5dfe)
   has a city order whose target is byte +0xf >> 1. If the city is not the current side's (side byte +0x15 of
   the 0x41-byte records), a result of 558d:0851 for it that is non-zero returns 1 and otherwise every selected
   army (list at state +0x40) loses its order (low nibble of +0xe, bits above bit 0 of +0xf, destination -1 at
   +0x12 / +0x14) and 0 is returned. Else the neighbour cities of the city at the leader's cell (828e:044a),
   or of the target (57ea:01f6, lists in scratch), are weighed: an unflagged neighbour (ai +0x11e) whose attack
   estimate (623c:15c5, when ds:0x11a is set) is 75 or better and nearest to the leader (mapDistance) is the
   new target, and every selected army is ordered to it (order 1, 623c:0c7e) and 1 returned. With no such
   neighbour, when ds:0x124 is set and the turn number is under 10, each selected army is marched to its
   target (57ea:0e4b, army, -1) and 0 is returned; else 1. */
static int16_t retargetCapturedCity(const uint8_t *cities, const uint8_t *items, const uint8_t *sites,
                                    const uint8_t *side, const uint8_t *ai, const uint8_t *flag11a,
                                    const uint8_t *flag124, const uint8_t *armyCount, uint8_t *armies,
                                    uint8_t *state, uint8_t *lastResult, const uint8_t *result,
                                    uint8_t *scratch)
{
    uint8_t *leader = armies + armyOffset(state + 0x64);
    int16_t target = (leader[0xf] >> 1) & 0x7f;
    int16_t x = (int16_t)word16(leader, 0);
    int16_t y = (int16_t)word16(leader, 2);
    int16_t odds = 100;
    int16_t check = W2C_CALL(w2c_cityAttackAllowedBlocks)(target);
    int16_t here = W2C_CALL(w2c_cityAtTileBlocks)(x, y);
    int16_t best = -1;
    int16_t bestDistance = 1000;
    int16_t i;

    if ((int8_t)cities[(uint16_t)(target * 0x41 + 0x15)] != (int16_t)word16(side, 0)) {
        if (check != 0)
            return 1;
        for (i = 0; i < 8; i++) {
            uint8_t *army;

            if (!isSet(state + 0x40 + 4 * i))
                continue;
            army = armies + armyOffset(state + 0x40 + 4 * i);
            army[0xe] &= 0xf0;
            army[0xf] &= 1;
            put16(army, 0x14, 0xffff);
            put16(army, 0x12, 0xffff);
        }
        return 0;
    }
    if (here < 0 || W2C_CALL(w2c_neutralNeighboursBlocksx5)(here, scratch, scratch + 6) == 0)
        W2C_CALL(w2c_neutralNeighboursBlocksx5)(target, scratch, scratch + 6);
    for (i = 6; i != 0;) {
        const uint8_t *city;
        int16_t listed;
        int16_t distance;

        i--;
        listed = scratch[i];
        if (listed == 0xff)
            continue;
        if (ai[(uint16_t)(0x11e + listed)] & 1)
            continue;
        city = cities + (uint16_t)(listed * 0x41);
        if (word16(flag11a, 0) != 0) {
            odds = w2c_estimateComputerCityAttackBlock((int16_t)word16(city, 0), (int16_t)word16(city, 2), ai,
                                                       lastResult, result);
        }
        if (odds < 0x4b)
            continue;
        distance = w2c_mapDistance(x, y, (int16_t)word16(city, 0), (int16_t)word16(city, 2));
        if (distance < bestDistance) {
            bestDistance = distance;
            best = listed;
        }
    }
    if (best != -1) {
        for (i = 0; i < 8; i++) {
            uint8_t *army;

            if (!isSet(state + 0x40 + 4 * i))
                continue;
            army = armies + armyOffset(state + 0x40 + 4 * i);
            army[0xe] = (uint8_t)((army[0xe] & 0xf0) | 1);
            army[0xf] = (uint8_t)((army[0xf] & 1) | ((best & 0x7f) << 1));
            w2c_setArmyOrderTargetBlock(army, 1, best, side, cities, items, sites);
        }
        return 1;
    }
    if (word16(flag124, 0) == 0 || W2C_CALL(w2c_gameTurnNumberBlocks)() >= 10)
        return 1;
    for (i = 0; i < 8; i++) {
        const uint8_t *slot = state + 0x40 + 4 * i;
        int16_t k;
        int16_t found = -1;

        if (!isSet(slot))
            continue;
        for (k = (int16_t)word16(armyCount, 0); k != 0;) {
            k--;
            if (word16(slot, 2) == 0x1e1d && word16(slot, 0) == (uint16_t)(k * 0x16 + 0x8880)) {
                found = k;
                break;
            }
        }
        if (found != -1)
            W2C_CALL(w2c_marchArmyToTargetBlocks)(found, -1);
    }
    return 0;
}

int16_t w2c_retargetCapturedCityBlock(const uint8_t *cities, const uint8_t *items, const uint8_t *sites,
                                      const uint8_t *side, const uint8_t *ai, const uint8_t *flag11a,
                                      const uint8_t *flag124, const uint8_t *armyCount, uint8_t *armies,
                                      uint8_t *state, uint8_t *lastResult, const uint8_t *result,
                                      uint8_t *scratch)
{
    int16_t answer = retargetCapturedCity(cities, items, sites, side, ai, flag11a, flag124, armyCount, armies,
                                          state, lastResult, result, scratch);

    for (int16_t i = 0; i < 12; i++)
        scratch[i] = 0;
    return answer;
}

/* 1.02 5ad0:0000 (ai_phase_move): the computer's march controller. Every army of the current side (+5) with x not -1
   (word +0) has bit 0x200 of +0xc cleared, and set again when its byte +7 is under 2 (signed). Then, army by
   army from 8c07:05c4 (nearest unmarked, each marked 0x200 at once): armies with destination x (+0x12)
   negative or byte +7 under 2 are skipped; 8c07:06eb selects its group; with order nibble (+0xe & 0xf) 0, or
   order 1 whose city index (+0xf >> 1 & 0x7f) is beyond the city count (ds:0x157b), equals the word at ai
   +0x46 or whose city cell has a class other than 0xa (cls, ds:0x710), every selected army (state +0x40) loses
   its order, gets destination -1 and bit 0x40, and the loop goes on. Otherwise an army with flag 0x80 first
   goes through 5ad0:05ff (0 skips it). An army with a city order to a city of its own side steers the leader
   (state +0x64) to the city cell plus one, and the leader marches (1a8b:0001, x, y, 0). Returns 1. */
int16_t w2c_marchComputerArmiesBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                     uint8_t *state, const uint8_t *cityCount, const uint8_t *cities,
                                     const uint8_t *items, const uint8_t *sites, const uint8_t *ai,
                                     const uint8_t *map, const uint8_t *cls, uint8_t *selection,
                                     const uint8_t *flag11a, const uint8_t *flag124, uint8_t *lastResult,
                                     const uint8_t *result, uint8_t *scratch)
{
    int16_t i;
    uint16_t offset;

    for (i = (int16_t)word16(armyCount, 0); i != 0;) {
        uint8_t *army;

        i--;
        army = armies + (uint16_t)(i * 0x16);
        if (army[5] != (uint8_t)word16(side, 0) || (int16_t)word16(army, 0) == -1)
            continue;
        put16(army, 0xc, (uint16_t)(word16(army, 0xc) & 0xfdff));
        if ((int8_t)army[7] < 2)
            put16(army, 0xc, (uint16_t)(word16(army, 0xc) | 0x200));
    }
    while ((offset = w2c_nextComputerArmyBlock(armies, armyCount, side, selection)) != 0) {
        uint8_t *army = armies + (uint16_t)(offset - 0x8880);
        const uint8_t *city;
        uint8_t *leader;
        uint16_t index;
        int reset = 0;

        put16(army, 0xc, (uint16_t)(word16(army, 0xc) | 0x200));
        if ((int16_t)word16(army, 0x12) < 0 || (int8_t)army[7] < 2)
            continue;
        W2C_CALL(w2c_selectArmyGroupBlocks)(army);
        index = (uint16_t)((army[0xf] >> 1) & 0x7f);
        if ((army[0xe] & 0xf) == 0) {
            reset = 1;
        } else if ((army[0xe] & 0xf) == 1) {
            city = cities + (uint16_t)(index * 0x41);
            if (index >= word16(cityCount, 0) || index == word16(ai, 0x46) ||
                cls[map[(uint16_t)((int16_t)word16(city, 2) * 0xe0 + (int16_t)word16(city, 0) * 2)]] != 0xa)
                reset = 1;
        }
        if (reset) {
            for (i = 7; i >= 0; i--) {
                uint8_t *selected;

                if (!isSet(state + 0x40 + 4 * i))
                    continue;
                selected = armies + armyOffset(state + 0x40 + 4 * i);
                selected[0xe] &= 0xf0;
                selected[0xf] &= 1;
                put16(selected, 0x14, 0xffff);
                put16(selected, 0x12, 0xffff);
                put16(selected, 0xc, (uint16_t)(word16(selected, 0xc) | 0x40));
            }
            continue;
        }
        if ((word16(army, 0xc) & 0x80) != 0 &&
            w2c_retargetCapturedCityBlock(cities, items, sites, side, ai, flag11a, flag124, armyCount, armies,
                                          state, lastResult, result, scratch) == 0)
            continue;
        leader = armies + armyOffset(state + 0x64);
        index = (uint16_t)((army[0xf] >> 1) & 0x7f);
        city = cities + (uint16_t)(index * 0x41);
        if ((army[0xe] & 0xf) == 1 && (int8_t)city[0x15] == (int16_t)word16(side, 0)) {
            put16(leader, 0x12, (uint16_t)(word16(city, 0) + 1));
            put16(leader, 0x14, (uint16_t)(word16(city, 2) + 1));
        }
        W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)word16(leader, 0x12), (int16_t)word16(leader, 0x14), 0);
    }
    return 1;
}
