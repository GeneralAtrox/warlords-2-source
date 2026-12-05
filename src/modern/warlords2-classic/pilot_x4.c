#include "pilot_x4.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

/* The 22-byte army record `index` of the army block (2e1d:0x8880). */
static uint8_t *armyAt(uint8_t *armies, uint16_t index)
{
    return armies + (uint16_t)(index * 0x16);
}

/* 1.02 57ea:01f6 (ai_neutral_neighbours): lists the neutral cities beside city `city`. For each of its six link
   slots (byte city*6+slot of the link block, ds:0x40ea; 0xff is none) the neighbour counts when it is not the
   AI block's word +0x46, stands on a tile whose class (3c04:0x710) is 10 and has owner byte 0xf (+0x15 of its
   city record), and, once one is counted, a slot of 2 or more must have a cost (byte +0x258 of the link block)
   below 0x14. firstOut (when not NULL) gets the neighbour or 0xff per slot, costOut the cost or 0. Returns the
   number counted. */
int16_t w2c_neutralNeighboursBlock(int16_t city, uint8_t *firstOut, uint8_t *costOut, const uint8_t *links,
                                   const uint8_t *ai, const uint8_t *cities, const uint8_t *tiles,
                                   const uint8_t *classes)
{
    int16_t count = 0;
    for (int16_t slot = 0; slot < 6; slot++) {
        uint16_t at = (uint16_t)(city * 6 + slot);
        if (firstOut)
            firstOut[slot] = 0xff;
        if (costOut)
            costOut[slot] = 0;
        uint16_t neighbour = links[at];
        if (neighbour == 0xff)
            continue;
        if (word16(ai, 0x46) == neighbour)
            continue;
        const uint8_t *record = cities + (uint16_t)(neighbour * 0x41);
        uint16_t tile = (uint16_t)(word16(record, 2) * 0xe0 + word16(record, 0) * 2);
        if (classes[tiles[tile]] != 0xa)
            continue;
        if (record[0x15] != 0xf)
            continue;
        if (count != 0 && slot >= 2 && links[(uint16_t)(at + 0x258)] >= 0x14)
            continue;
        if (firstOut)
            firstOut[slot] = (uint8_t)neighbour;
        if (costOut)
            costOut[slot] = links[(uint16_t)(at + 0x258)];
        count++;
    }
    return count;
}

/* 1.02 57ea:0935 (find_neutral_target_below_limit): the last (highest slot) neutral neighbour of `city`
   (w2c_neutralNeighboursBlock) whose signed reservation byte is below 3, else 0xff. */
int16_t w2c_unreservedNeutralBlock(int16_t city, const uint8_t *reservations, const uint8_t *links,
                                   const uint8_t *ai, const uint8_t *cities, const uint8_t *tiles,
                                   const uint8_t *classes)
{
    uint8_t neighbours[6], costs[6];
    if (w2c_neutralNeighboursBlock(city, neighbours, costs, links, ai, cities, tiles, classes) == 0)
        return 0xff;
    for (int16_t slot = 5; slot >= 0; slot--) {
        uint16_t neighbour = neighbours[slot];
        if (neighbour == 0xff)
            continue;
        if ((int8_t)reservations[neighbour] < 3)
            return (int16_t)neighbour;
    }
    return 0xff;
}

/* 1.02 57ea:0a3e (nearest_matching_army_distance): the least map distance from (x, y) to an army, 1000 when none
   qualifies. Armies run from the last down. One with owner byte (+5) 0xf is skipped; owner -1 skips the current
   side's own armies (low byte of 3c04:0x110), any other owner wants that signed owner byte. While the word at
   3c04:0x124 is set the army's tile must also pass 623c:16ae (an original callee). */
int16_t w2c_nearestArmyDistanceBlock(int16_t x, int16_t y, int16_t owner, const uint8_t *armyCount,
                                     const uint8_t *armies, const uint8_t *side, const uint8_t *flag124)
{
    int16_t best = 1000;
    uint16_t index = word16(armyCount, 0);
    while (index-- != 0) {
        const uint8_t *army = armies + (uint16_t)(index * 0x16);
        int16_t armyX = (int16_t)word16(army, 0), armyY = (int16_t)word16(army, 2);
        if (army[5] == 0xf)
            continue;
        if (owner == -1) {
            if (army[5] == side[0])
                continue;
        } else if ((int16_t)(int8_t)army[5] != owner) {
            continue;
        }
        if (word16(flag124, 0) != 0 && W2C_CALL(w2c_visibleNearArmyBlocks)(armyX, armyY) == 0)
            continue;
        int16_t distance = w2c_mapDistance(x, y, armyX, armyY);
        if (distance < best)
            best = distance;
    }
    return best;
}

/* 1.02 57ea:0e4b (advance_single_unit): makes army `army` the only member of a party (party word 0, the other
   seven -1) and orders it (623c:0ae7, kind 4, index 0, flag 0x20). Then, with a budget of (signed byte +7)/5 + 1,
   it repeats 57ea:0f46 (army, flag) while the army's byte +7 is at least 2, ending when the army has not moved,
   its byte +7 is below 4, the budget is spent or its flag word (+0xc) lacks 0x20. party is the caller's 8-word
   array (the original's stack frame). */
void w2c_scoutFromCityBlock(int16_t army, int16_t flag, uint8_t *armies, int16_t *party)
{
    uint8_t *record = armyAt(armies, (uint16_t)army);
    for (int16_t i = 7; i >= 0; i--)
        party[i] = -1;
    party[0] = army;
    W2C_CALL(w2c_issueCityOrderBlocks)(party, 4, 0, 0x20);
    int16_t budget = (int16_t)((int8_t)record[7] / 5 + 1);
    while ((int8_t)record[7] >= 2) {
        uint16_t x = word16(record, 0), y = word16(record, 2);
        W2C_CALL(w2c_advanceUnitStepBlocks)(army, flag);
        if (word16(record, 0) == x && word16(record, 2) == y)
            return;
        if ((int8_t)record[7] < 4 || budget == 0 || (word16(record, 0xc) & 0x20) == 0)
            return;
        budget--;
    }
}

/* The reserve a city keeps back from an expedition (57ea:03aa and 57ea:0b19): the nearest-army distance `near`
   (to an army other than the current side's) gives 1 when below 15 and 2 when below 5, plus 1 when the AI block's
   word +0x48 is set, plus the sum of its eight words at +0x40c capped at 2. */
static int16_t reserveFor(int16_t near, const uint8_t *ai)
{
    int16_t reserve = near < 0xf ? 1 : 0;
    reserve = (int16_t)(reserve + (near < 5 ? 2 : 0));
    if (word16(ai, 0x48) != 0)
        reserve++;
    int16_t total = 0;
    for (int16_t i = 7; i >= 0; i--)
        total = (int16_t)(total + (int16_t)word16(ai, (uint16_t)(0x40c + 2 * i)));
    return (int16_t)(reserve + (total > 2 ? 2 : total));
}

/* 1.02 57ea:03aa (dispatch_neutral_attack_groups): sends the current side's idle armies standing in city `city`
   out toward neutral cities. The city keeps a reserve (reserveFor); the armies that follow (current side, byte
   +0xe bits 4..6 and 0..3 clear, flag word +0xc without 0x40, on the city's tile) fill `party`, up to 8, each
   skipped first while the reserve lasts. They are ranked by signed byte +6, strongest first (those of rank 0 or
   less stay out), and handed on in groups of 8, or of 1 while the word at 3c04:0x11a is zero, to
   w2c_sendToPassiveNeutralBlock, which returns through the word the function returns (1 at the start when
   3c04:0x124 is set). A round stops when the group is empty, or when the reserve is 0, 3c04:0x124 is set and the
   nearest army is under 15 away. Returns the flag word, 0 when no army was found. */
int16_t w2c_musterNeutralGroupBlock(W2cRandom *r, int16_t city, uint8_t *reservations, int16_t *party,
                                    const uint8_t *side, const uint8_t *flag11a, const uint8_t *flag124,
                                    const uint8_t *ai, const uint8_t *cities, const uint8_t *links,
                                    const uint8_t *tiles, const uint8_t *classes, const uint8_t *armyCount,
                                    uint8_t *armies, uint8_t *lastTarget, uint8_t *lastCity,
                                    uint8_t **leader)
{
    int16_t sorted[8];
    const uint8_t *home = cities + (uint16_t)(city * 0x41);
    int16_t homeX = (int16_t)word16(home, 0), homeY = (int16_t)word16(home, 2);
    int16_t near = w2c_nearestArmyDistanceBlock(homeX, homeY, -1, armyCount, armies, side, flag124);
    int16_t flag = word16(flag124, 0) != 0 ? 1 : 0;
    int16_t limit = word16(flag11a, 0) != 0 ? 8 : 1;
    int16_t reserveAtStart = reserveFor(near, ai), reserve = reserveAtStart;
    for (int16_t i = 7; i >= 0; i--)
        sorted[i] = party[i] = -1;
    int16_t found = 0;
    uint16_t index = word16(armyCount, 0);
    while (index-- != 0) {
        const uint8_t *army = armyAt(armies, index);
        if (army[5] != side[0] || ((army[0xe] >> 4) & 7) != 0 || (word16(army, 0xc) & 0x40) != 0 ||
            (army[0xe] & 0xf) != 0 || (int16_t)word16(army, 0) != homeX || (int16_t)word16(army, 2) != homeY)
            continue;
        if (reserve != 0) {
            reserve--;
            continue;
        }
        party[found++] = (int16_t)index;
        if (found >= 8)
            break;
    }
    if (found == 0)
        return 0;
    int16_t placed = 0;
    for (;;) {
        int16_t pick = -1, best = 0;
        for (int16_t i = 7; i >= 0; i--) {
            if (party[i] == -1)
                continue;
            int16_t rank = (int8_t)armyAt(armies, (uint16_t)party[i])[6];
            if (rank > best) {
                pick = i;
                best = rank;
            }
        }
        if (pick == -1)
            break;
        sorted[placed++] = party[pick];
        party[pick] = -1;
    }
    for (;;) {
        int16_t count = 0;
        for (int16_t i = 7; i >= 0; i--)
            party[i] = -1;
        for (int16_t i = 0; i < 8; i++) {
            if (count >= limit)
                break;
            if (sorted[i] == -1)
                continue;
            party[count++] = sorted[i];
            sorted[i] = -1;
        }
        if (count == 0)
            break;
        if (reserveAtStart == 0 && word16(flag124, 0) != 0 &&
            w2c_nearestArmyDistanceBlock(homeX, homeY, -1, armyCount, armies, side, flag124) < 0xf)
            break;
        w2c_sendToPassiveNeutralBlock(r, city, count, reservations, party, &flag, side, flag11a, flag124, ai,
                                      cities, links, tiles, classes, armyCount, armies, lastTarget, lastCity,
                                      leader);
    }
    return flag;
}

/* 1.02 57ea:0b19 (dispatch_city_units_individually): like w2c_musterNeutralGroupBlock, but sends the idle armies
   of city `city` one at a time. The reserve is the same; the candidates must also pass (byte +4 is 0x1c and an
   AI block word at +0x24c + 0x5c * k, k 0..3, is set: skipped) and, when `flag` is set, have byte +4's entry of
   the table ds:0x45c4 (6 bytes each) nonzero. They are ranked as before and each in turn becomes the only army
   of w2c_scoutFromCityBlock(army, city), stopping when the reserve is 0, 3c04:0x124 is set and the nearest army
   is under 15 away. */
void w2c_musterNeutralSinglesBlock(int16_t city, int16_t flag, int16_t *party, uint8_t *armies,
                                   const uint8_t *armyCount, const uint8_t *side, const uint8_t *flag124,
                                   const uint8_t *ai, const uint8_t *cities, const uint8_t *capable)
{
    int16_t found[8], sorted[8];
    int16_t count = 0, marked = 0;
    const uint8_t *home = cities + (uint16_t)(city * 0x41);
    int16_t homeX = (int16_t)word16(home, 0), homeY = (int16_t)word16(home, 2);
    int16_t near = w2c_nearestArmyDistanceBlock(homeX, homeY, -1, armyCount, armies, side, flag124);
    for (int16_t k = 3; k >= 0; k--)
        if (word16(ai, (uint16_t)(k * 0x5c + 0x24c)) != 0)
            marked = 1;
    int16_t reserveAtStart = reserveFor(near, ai), reserve = reserveAtStart;
    for (int16_t i = 7; i >= 0; i--)
        found[i] = sorted[i] = -1;
    uint16_t index = word16(armyCount, 0);
    while (index-- != 0) {
        const uint8_t *army = armyAt(armies, index);
        if (army[5] != side[0] || ((army[0xe] >> 4) & 7) != 0 || (word16(army, 0xc) & 0x40) != 0)
            continue;
        if (army[4] == 0x1c && marked != 0)
            continue;
        if ((army[0xe] & 0xf) != 0)
            continue;
        if (flag != 0 && capable[(uint16_t)((int8_t)army[4] * 6)] == 0)
            continue;
        if ((int16_t)word16(army, 0) != homeX || (int16_t)word16(army, 2) != homeY)
            continue;
        if (reserve != 0) {
            reserve--;
            continue;
        }
        found[count++] = (int16_t)index;
        if (count >= 8)
            break;
    }
    if (count == 0)
        return;
    int16_t placed = 0;
    for (;;) {
        int16_t pick = -1, best = 0;
        for (int16_t i = 7; i >= 0; i--) {
            if (found[i] == -1)
                continue;
            int16_t rank = (int8_t)armyAt(armies, (uint16_t)found[i])[6];
            if (rank > best) {
                pick = i;
                best = rank;
            }
        }
        if (pick == -1)
            break;
        sorted[placed++] = found[pick];
        found[pick] = -1;
    }
    for (;;) {
        int16_t next = -1;
        for (int16_t i = 7; i >= 0; i--)
            found[i] = -1;
        for (int16_t i = 0; i < 8; i++) {
            if (sorted[i] == -1)
                continue;
            found[0] = sorted[i];
            sorted[i] = -1;
            break;
        }
        next = found[0];
        if (next == -1)
            return;
        if (reserveAtStart == 0 && word16(flag124, 0) != 0 &&
            w2c_nearestArmyDistanceBlock(homeX, homeY, -1, armyCount, armies, side, flag124) < 0xf)
            return;
        W2C_SCRATCH_SAVE(saved, party);
        w2c_scoutFromCityBlock(next, city, armies, party);
        W2C_SCRATCH_RESTORE(saved, party);
    }
}
