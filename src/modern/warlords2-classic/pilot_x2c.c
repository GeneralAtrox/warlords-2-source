#include "pilot_x2.h"

/* 1.02 563e:06e9 (attack_from_rally): sends the stack standing beside assault group `group`'s rally city at its
   best candidate target. The stack of the current side on (x + 1, y) of the group's city (+0x250; city x, y are
   at +2, +4 of the 0x41-byte records of `cities`, 3c04:0x157b) is collected (623c:12c9) into `list`, the
   caller's 8-word stack buffer; nothing is done when none stand there. Each candidate city (six words at +0x25a,
   -1 for none) is scored: t = max(0, 10 - q) with q = (word +0x272) / max(1, minMoves - 2) + 1, minMoves being the
   word at ds:0x5e00 (state +2, set by the collection), plus the attack estimate of the city (623c:15c5, run as
   the original), plus the word at +0x27e, plus 1d4, plus 100 when q is 1. Candidates count when the estimate
   is above 0x4b or eight armies stand together; the highest total, the first winning a tie, is taken. Without
   a candidate the result is 0. Otherwise the stack's leader slot is filled (563e:08b2), every army of the list
   gets group tag (group + 1) & 7 in bits 4..6 of its byte +0xe, the stack marches to the candidate (563e:0f1b,
   run as the original) and the result is 1. */
int16_t w2c_attackFromRallyBlock(W2cRandom *r, int16_t group, int16_t *list, uint8_t *ai, const uint8_t *cities,
                                 const uint8_t *currentSide, const uint8_t *armyCount, uint8_t *armies,
                                 uint8_t *state, uint8_t *twoMarked)
{
    (void)r;
    uint16_t home = (uint16_t)(2 + (int16_t)x2Word(ai, x2Group(group, 0x250)) * 0x41);
    int16_t best = -1, bestTotal = -1, found;

    found = w2c_collectStackAtTile((int16_t)(x2Word(cities, home) + 1), (int16_t)x2Word(cities, (uint16_t)(home + 2)),
                                   (uint8_t *)list, 0, currentSide, armyCount, armies, state, twoMarked);
    if (found == 0)
        return 0;
    for (int16_t k = 0; k < 6; k++) {
        int16_t candidate = (int16_t)x2Word(ai, x2Group(group, (uint16_t)(0x25a + 2 * k)));
        int16_t divisor, quotient, estimate, total, roll;
        uint16_t record;

        if (candidate == -1)
            continue;
        divisor = (int16_t)(x2Word(state, 2) - 2);
        if (divisor < 1)
            divisor = 1;
        quotient = (int16_t)((int16_t)x2Word(ai, x2Group(group, (uint16_t)(0x272 + 2 * k))) / divisor + 1);
        record = (uint16_t)(2 + candidate * 0x41);
        estimate = W2C_CALL(w2c_estimateCityAttackBlocks)((int16_t)x2Word(cities, record),
                                                             (int16_t)x2Word(cities, (uint16_t)(record + 2)));
        roll = W2C_ROLL(r, 1, 4, 0);
        total = (int16_t)(10 - quotient);
        if (total < 0)
            total = 0;
        total = (int16_t)(total + estimate + (int16_t)x2Word(ai, x2Group(group, (uint16_t)(0x27e + 2 * k))) + roll);
        if (quotient == 1)
            total = (int16_t)(total + 100);
        if (estimate <= 0x4b && found < 8)
            continue;
        if (total > bestTotal) {
            bestTotal = total;
            best = candidate;
        }
    }
    if (best == -1)
        return 0;
    w2c_registerAssaultLeaderBlock(group, list, armies, ai);
    for (int16_t k = 8; k-- != 0;) {
        if (list[k] == -1)
            continue;
        armies[x2Army(list[k], 0xe)] =
            (uint8_t)((armies[x2Army(list[k], 0xe)] & 0x8f) | (uint8_t)(((group + 1) & 7) << 4));
    }
    W2C_CALL(w2c_marchAssaultRosterBlocks)(group, list, best);
    return 1;
}

/* One pass over the body of 563e:0996 for leader slot `slot` of group `group`: returns 1 when the original loops
   again on the same slot, 0 to go on to the next one. */
static int gatherSlot(int16_t group, int16_t slot, int16_t *list, uint8_t *ai, const uint8_t *cities,
                      const uint8_t *scan, const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                      const uint8_t *tiles, const uint8_t *classes, const uint8_t *flags,
                      const uint8_t *currentSide, const uint8_t *armyCount, uint8_t *armies, uint8_t *state,
                      uint8_t *twoMarked)
{
    int16_t army, result;
    uint8_t order;

    w2c_pruneAssaultLeadersBlock(group, currentSide, armies, ai);
    army = (int16_t)x2Word(ai, x2Group(group, (uint16_t)(0x28a + 2 * slot)));
    if (army == -1)
        return 0;
    order = armies[x2Army(army, 0xe)];
    if (w2c_collectStackAtTileByOrder((int16_t)x2Word(armies, x2Army(army, 0)),
                                      (int16_t)x2Word(armies, x2Army(army, 2)), (uint8_t *)list,
                                      (int16_t)((order >> 4) & 7), (int16_t)(order & 0xf), 0, currentSide,
                                      armyCount, armies, state, twoMarked) == 0)
        return 0;
    W2C_CALL(w2c_stackMovementModeBlocks)();
    W2C_CALL(w2c_scanThisArmyLocBlocks)(15, (int16_t)x2Word(armies, x2Army(army, 0)),
                                        (int16_t)x2Word(armies, x2Army(army, 2)), (int16_t)x2Word(scan, 2),
                                        (int16_t)x2Word(scan, 0));
    result = w2c_assaultCityDetourBlock(group, list, (int16_t)x2Word(ai, x2Group(group, 0x24e)), 15, pathReady,
                                        pathHandle, pathPointer, cities, state + 2, tiles, classes, flags,
                                        currentSide, armyCount, armies,
                                        armies + (uint16_t)(x2Word(state, 0x64) - 0x8880));
    if (result == 0) {
        int16_t tag = -1;

        for (int16_t k = 8; k-- != 0;) {
            if (list[k] == -1)
                continue;
            if ((armies[x2Army(list[k], 0xe)] & 0xf) == 1)
                tag = (armies[x2Army(list[k], 0xf)] >> 1) & 0x7f;
            break;
        }
        if (tag != -1)
            W2C_CALL(w2c_marchAssaultRosterBlocks)(group, list, tag);
        return 0;
    }
    return result != 1 && result != 3;
}

/* 1.02 563e:0996 (gather_assault_parties): for each of the four leader slots of assault group `group` (last
   first), prunes the group's leaders (563e:1251), takes the slot's army, collects its stack by its order byte
   (623c:13b2) and, when a stack is there, runs stack_movement_mode (1c8c:0529) and the scan (1555:1ab9, distance
   15, the scan words at ds:0x5dfa bonus and 0x5dfc status) as originals, then the city detour (563e:0b49, side
   word +0x24e, distance 15; the limit is state +2, the leader record the one the far pointer at state +0x64
   points at). A detour result of 0 marches the stack by the group tag (563e:0f1b): the first listed army's low
   order nibble 1 gives bits 1..7 of its byte +0xf as the city; results 1 and 3 end the slot, any other repeats it.
   Always returns 1. `list` is the caller's 8-word stack buffer. */
int16_t w2c_gatherAssaultPartiesBlock(int16_t group, int16_t *list, uint8_t *ai, const uint8_t *cities,
                                      const uint8_t *scan, const uint8_t *pathReady, uint8_t **pathHandle,
                                      uint8_t **pathPointer, const uint8_t *tiles, const uint8_t *classes,
                                      const uint8_t *flags, const uint8_t *currentSide, const uint8_t *armyCount,
                                      uint8_t *armies, uint8_t *state, uint8_t *twoMarked)
{
    for (int16_t slot = 4; slot-- != 0;)
        while (gatherSlot(group, slot, list, ai, cities, scan, pathReady, pathHandle, pathPointer, tiles, classes,
                          flags, currentSide, armyCount, armies, state, twoMarked))
            ;
    return 1;
}

/* 1.02 563e:00ca (run_assault_party): runs one assault group; returns 1 when it stays active. cityAtTile
   (828e:044a, run as the original) of the current side's capital (words +0xe, +0x10 of its 0x14-byte record in
   `sides`, 3c04:0x185) names a city; when that is neither neutral (15) nor the current side's, some other
   group's side word (+0x24e) has to match its owner or the oldest assault is abandoned and 0 is returned.
   Then the group is revalidated (563e:041c, original; 0 cancels it and returns 0), its rally adjusted (563e:1579,
   original), and when another group has the same city or the city is not the current side's its rally is
   replaced (563e:02ed, original; 0 returns 0). The parties are gathered (563e:0996), the garrison of the rally
   city positioned (5ca7:023f, original), the attack from the rally run (563e:06e9) and, if it succeeded and the
   city is still named, the garrison positioned again. A group whose counter (+0x24c) is zero then returns 0;
   otherwise the group's support (563e:16fd, original) runs and 1 is returned. `stack` is the caller's 10-word
   stack area: the attack list is at its start, the gather list two words further. */
int16_t w2c_runAssaultPartyBlock(int16_t group, W2cRandom *r, int16_t *stack, uint8_t *ai, const uint8_t *cities,
                                 const uint8_t *sides, const uint8_t *currentSide, const uint8_t *armyCount,
                                 uint8_t *armies, uint8_t *state, uint8_t *twoMarked, const uint8_t *scan,
                                 const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                                 const uint8_t *tiles, const uint8_t *classes, const uint8_t *flags)
{
    int16_t side = (int16_t)x2Word(currentSide, 0);
    uint16_t capital = (uint16_t)(side * 0x14);
    int16_t city = W2C_CALL(w2c_cityAtTileBlocks)((int16_t)x2Word(sides, (uint16_t)(capital + 0xe)),
                                                  (int16_t)x2Word(sides, (uint16_t)(capital + 0x10)));
    uint8_t owner = cities[(uint16_t)(2 + city * 0x41 + 0x15)];
    int dup = 0;

    if (owner != 0xf && (int16_t)(int8_t)owner != side) {
        int tied = 0;

        for (uint16_t n = x2Word(ai, 0x24a); n != 0;) {
            int16_t other = (int16_t)--n;

            if (x2Word(ai, x2Group(other, 0x24c)) != 0 &&
                (int16_t)(int8_t)owner == (int16_t)x2Word(ai, x2Group(other, 0x24e)))
                tied = 1;
        }
        if (!tied) {
            w2c_abandonOldestAssaultBlock(ai);
            return 0;
        }
    }
    if (W2C_CALL(w2c_revalidateAssaultBlocks)(group) == 0) {
        w2c_cancelAssaultGroupBlock(group, ai);
        return 0;
    }
    W2C_CALL(w2c_adjustIsolatedRallyBlocks)(group);
    for (uint16_t n = x2Word(ai, 0x24a); n != 0;) {
        int16_t other = (int16_t)--n;

        if (x2Word(ai, x2Group(other, 0x24c)) != 0 && other != group &&
            x2Word(ai, x2Group(other, 0x250)) == x2Word(ai, x2Group(group, 0x250)))
            dup = 1;
    }
    if (dup || (int16_t)(int8_t)cities[(uint16_t)(2 + (int16_t)x2Word(ai, x2Group(group, 0x250)) * 0x41 + 0x15)] !=
                   side) {
        if (W2C_CALL(w2c_replaceAssaultRallyBlocks)(group) == 0)
            return 0;
    }
    w2c_gatherAssaultPartiesBlock(group, stack + 2, ai, cities, scan, pathReady, pathHandle, pathPointer, tiles,
                                  classes, flags, currentSide, armyCount, armies, state, twoMarked);
    if (x2Word(ai, x2Group(group, 0x24c)) == 0)
        return 0;
    W2C_CALL(w2c_positionCityGarrisonBlocks)((int16_t)x2Word(ai, x2Group(group, 0x250)), 1);
    if (w2c_attackFromRallyBlock(r, group, stack, ai, cities, currentSide, armyCount, armies, state, twoMarked) !=
            0 &&
        (int16_t)x2Word(ai, x2Group(group, 0x250)) >= 0)
        W2C_CALL(w2c_positionCityGarrisonBlocks)((int16_t)x2Word(ai, x2Group(group, 0x250)), 1);
    if (x2Word(ai, x2Group(group, 0x24c)) == 0)
        return 0;
    W2C_CALL(w2c_assaultSupportBlocks)(group);
    return 1;
}

/* 1.02 563e:0000 (prepare_computer_assaults): does nothing when the AI block's first word is 0. Otherwise the
   suppliers are reviewed (59bf:01b3, original), every city of the current side with state 7 (byte +0x56 + city
   of the AI block) gets state 8, and each assault group (count at +0x24a) with a nonzero counter (+0x24c) marks
   its city (+0x250) state 7, runs (563e:00ca) and, when that returns nonzero, counts one more (+0x24c). The
   arguments are those of runAssaultPartyBlock less the group. */
void w2c_prepareComputerAssaultsBlock(W2cRandom *r, int16_t *stack, uint8_t *ai, const uint8_t *cities,
                                      const uint8_t *sides, const uint8_t *currentSide, const uint8_t *armyCount,
                                      uint8_t *armies, uint8_t *state, uint8_t *twoMarked, const uint8_t *scan,
                                      const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                                      const uint8_t *tiles, const uint8_t *classes, const uint8_t *flags)
{
    if (x2Word(ai, 0) == 0)
        return;
    W2C_CALL(w2c_reviewAssaultSuppliersBlocks)();
    for (uint16_t n = x2Word(cities, 0); n != 0;) {
        uint16_t city = --n;

        if ((int16_t)(int8_t)cities[(uint16_t)(2 + city * 0x41 + 0x15)] != (int16_t)x2Word(currentSide, 0))
            continue;
        if (ai[(uint16_t)(city + 0x56)] == 7)
            ai[(uint16_t)(city + 0x56)] = 8;
    }
    if (x2Word(ai, 0x24a) == 0)
        return;
    for (int16_t group = 0; (int16_t)x2Word(ai, 0x24a) > group; group++) {
        if (x2Word(ai, x2Group(group, 0x24c)) == 0)
            continue;
        ai[(uint16_t)(x2Word(ai, x2Group(group, 0x250)) + 0x56)] = 7;
        if (w2c_runAssaultPartyBlock(group, r, stack, ai, cities, sides, currentSide, armyCount, armies, state,
                                     twoMarked, scan, pathReady, pathHandle, pathPointer, tiles, classes, flags))
            x2Put(ai, x2Group(group, 0x24c), (uint16_t)(x2Word(ai, x2Group(group, 0x24c)) + 1));
    }
}
