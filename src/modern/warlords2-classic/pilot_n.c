#include "pilot_n.h"

W2C_CALLEE_HOOK(int16_t, w2c_armySlotForPlanBlocks, (int16_t city, int16_t *slot))
W2C_CALLEE_HOOK(void, w2c_scanThisArmyLocBlocks, (int16_t distance, int16_t x, int16_t y, int16_t status,
                                                  int16_t bonus))
W2C_CALLEE_HOOK(int16_t, w2c_chooseAlternateCityBlocks, (int16_t x, int16_t y, int16_t war))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

/* 1.02 5db9:05b9 (FUN_5db9_05b9): unlocks side `side`'s handle (the table of far handles at ds:0x40ca) unless
   ds:0x836 is set and `side` is the current side (3c04:0x110). Unlocking has no native effect (block_hooks.h). */
void w2c_unlockSideBlock(int16_t side)
{
    (void)side;
}

/* 1.02 5db9:063d (FUN_5db9_063d): unlocks the handle at ds:0x40c6 unless ds:0x836 is set. No native effect. */
void w2c_unlockSharedBlock(void) {}

/* 1.02 7087:11e2 (armytype_unlock): unlocks the army-type handle at ds:0xe88. No native effect. */
void w2c_armytypeUnlock(void) {}

/* 1.02 6f8c:07d3 (FUN_6f8c_07d3): unlocks the record-buffer handle at ds:0xe4c. No native effect. */
void w2c_releaseRecordBuffer(void) {}

/* 1.02 6f8c:076d (FUN_6f8c_076d): makes the 0x321-byte record buffer on first use (handle at ds:0xe4c, its last
   byte cleared) and locks it into the far pointer at ds:0x4464. The original locks, clears, unlocks and locks
   again; natively the block never moves, so the pointer is the block. */
void w2c_openRecordBuffer(uint8_t **handle, uint8_t **pointer)
{
    if (*handle == NULL) {
        *handle = w2c_blockAlloc(0x321);
        (*handle)[0x320] = 0;
    }
    *pointer = *handle;
}

/* 1.02 5db9:0c83 (ai_city_for_type): the current side's city whose AI state (byte +0x56 + city of the AI block,
   the far pointer at ds:0x40ee) asks for an army it can build for a plan, by the highest readiness (byte +0xba +
   city, less 4 for states 2 and 3). Cities run from the last down; owner is city byte +0x15 against the low byte
   of the side word. State 8 becomes 0x0e when no army fits, state 14 becomes 8 when one does. `type` is only
   read by an empty loop in the original. armySlotForPlan (623c:1a4d) runs through W2C_CALL. */
int16_t w2c_aiCityForType(int16_t type, const uint8_t *side, const uint8_t *cities, uint8_t *ai)
{
    int16_t best = -1, result = -1;
    uint16_t city = word16(cities, 0);
    (void)type;
    while (city-- != 0) {
        if (cities[(uint16_t)(2 + city * 0x41 + 0x15)] != side[0])
            continue;
        int16_t slot = 0, penalty = 0;
        int wanted = 0;
        switch (ai[(uint16_t)(0x56 + city)]) {
        case 2:
        case 3:
            if (ai[(uint16_t)(0xba + city)] < 4)
                break;
            penalty = 4;
            /* fall through */
        case 4:
        case 5:
            wanted = W2C_CALL(w2c_armySlotForPlanBlocks)((int16_t)city, &slot) == 0;
            break;
        case 8:
            if (W2C_CALL(w2c_armySlotForPlanBlocks)((int16_t)city, &slot) == 0) {
                ai[(uint16_t)(0x56 + city)] = 0x0e;
                wanted = 1;
            }
            break;
        case 14:
            if (W2C_CALL(w2c_armySlotForPlanBlocks)((int16_t)city, &slot) == 0)
                wanted = 1;
            else
                ai[(uint16_t)(0x56 + city)] = 8;
            break;
        default:
            break;
        }
        if (wanted) {
            int16_t readiness = (int16_t)(ai[(uint16_t)(0xba + city)] - penalty);
            if (readiness > best) {
                best = readiness;
                result = (int16_t)city;
            }
        }
    }
    return result;
}

/* 1.02 623c:1851 (FUN_623c_1851): scans from the leader's square (the point behind the far pointer at
   ds:0x5e62) at distance 15 with the scan status word ds:0x5dfc and bonus word ds:0x5dfa (scanThisArmyLoc,
   1555:1ab9), then lets chooseAlternateCity (623c:1885) pick from that square for a war. */
void w2c_rescanLeaderAlternate(const uint8_t *leader, const uint8_t *scan)
{
    int16_t x = (int16_t)word16(leader, 0), y = (int16_t)word16(leader, 2);
    W2C_CALL(w2c_scanThisArmyLocBlocks)(15, x, y, (int16_t)word16(scan, 2), (int16_t)word16(scan, 0));
    W2C_CALL(w2c_chooseAlternateCityBlocks)(x, y, 1);
}
