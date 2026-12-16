#include "pilot_r.h"

#include <stdio.h>
#include <string.h>

#include "pilot_a.h"
#include "pilot_d.h"
#include "pilot_g.h"
#include "pilot_h.h"
#include "pilot_n.h"
#include "pilot_i.h"
#include "pilot_l.h"

W2C_CALLEE_HOOK(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment))
W2C_CALLEE_HOOK(void, w2c_pathInitBlocks, (void))
W2C_CALLEE_HOOK(uint32_t, w2c_autoUiBeingAttackedBlocks, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_cityAtTileBlocks, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_countCitiesOwnedBlocks, (void))
W2C_CALLEE_HOOK(int16_t, w2c_gameTurnNumberBlocks, (void))
W2C_CALLEE_HOOK(void, w2c_assaultConquestBlocks, (int16_t city, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_checkQuestBlocks, (int16_t kind, int16_t a, int16_t b, int16_t c, int16_t d))
W2C_CALLEE_HOOK(void, w2c_selectArmyGroupBlocks, (uint8_t *army))
W2C_CALLEE_HOOK(int16_t, w2c_marchComputerStackBlocks, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_listCarriedItemsBlocks, (int16_t mode, int16_t a, int16_t b, uint8_t *army))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 1b62:09ce (FUN_1b62_09ce): when the word at ds:0x2bda is set, sorts the current stack's army list
   (the pointers at ds:0x5e3e, count at ds:0x5dfe) by rank without preferring marked ones. state is the block at
   ds:0x5dfe, the list inside it at +0x40. */
void w2c_sortCurrentStackByRank(const uint8_t *twoMarked, uint8_t *state, const uint8_t *armies,
                                const uint8_t *typeTable)
{
    if (word16(twoMarked, 0) != 0)
        w2c_sortArmyPointersByRank((int16_t)word16(state, 0), state + 0x40, 0, state, twoMarked, armies,
                                   typeTable);
}

/* 1.02 6f8c:07e5 (FUN_6f8c_07e5): opens the record buffer (handle ds:0xe4c, far pointer ds:0x4464) and returns
   its last byte (+0x320) as a signed byte. */
int16_t w2c_recordBufferLastByte(uint8_t **handle, uint8_t **pointer)
{
    w2c_openRecordBuffer(handle, pointer);
    return (int8_t)(*pointer)[0x320];
}

/* 1.02 1555:1b0a (FUN_1555_1b0a): makes the path buffers on first use (the ready word at ds:0xde, path_init
   1555:02f2), then locks the path handle ds:0x3f86 into the far pointer ds:0x3f7a. */
void w2c_lockPathBuffer(const uint8_t *ready, uint8_t **handle, uint8_t **pointer)
{
    if (word16(ready, 0) == 0)
        W2C_CALL(w2c_pathInitBlocks)();
    *pointer = *handle;
}

/* 1.02 67cc:2065 (advisor_simulate_wins): runs the attack at (x, y) 19 times (auto_ui_being_attacked, 67cc:124a) and
   counts the runs for which the word at +6 of the far pointer it returns is above 0, then returns half the count
   (rounded toward zero). With its flag 0 that callee resolves the fight, fills the four result words at ds:0x412c
   (+6: the count of nonzero bytes at ds:0x4225) and returns ds:0x412c, so result is that block. */
int16_t w2c_advisorSimulateWins(int16_t x, int16_t y, const uint8_t *result)
{
    int16_t wins = 0;
    for (int16_t i = 0; i < 0x13; i++) {
        (void)W2C_CALL(w2c_autoUiBeingAttackedBlocks)(x, y, 0);
        if ((int16_t)word16(result, 6) > 0)
            wins++;
    }
    return (int16_t)(wins / 2);
}

/* 1.02 57ea:1581 (FUN_57ea_1581): sets army `army`'s target (record +0x12, +0x14) to (x, y), selects its group
   (8c07:06eb), moves the stack to the selected leader's own +0x12/+0x14 point (1a8b:0001, move_stack_to) and, when
   that returns 1, clears flag 0x20 (word +0xc), the low nibble of +0xe and all but bit 0 of +0xf. It then sets
   flag 0x40 and puts -1 in both target words and 0 in +0x11. armies is the record block at 2e1d:0x8880 (22 bytes
   each); leader is the far pointer at ds:0x5e62 as the select call leaves it. */
void w2c_setArmyTargetAndMarch(int16_t army, int16_t x, int16_t y, uint8_t *armies, uint8_t **leader)
{
    uint8_t *record = armies + (uint16_t)(army * 0x16);
    put16(record, 0x12, (uint16_t)x);
    put16(record, 0x14, (uint16_t)y);
    W2C_CALL(w2c_selectArmyGroupBlocks)(record);
    if (W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)word16(*leader, 0x12), (int16_t)word16(*leader, 0x14),
                                               0) == 1) {
        put16(record, 0xc, (uint16_t)(word16(record, 0xc) & 0xffdf));
        record[0xe] &= 0xf0;
        record[0xf] &= 1;
    }
    put16(record, 0xc, (uint16_t)(word16(record, 0xc) | 0x40));
    put16(record, 0x14, 0xffff);
    put16(record, 0x12, 0xffff);
    record[0x11] = 0;
}

/* 1.02 5e97:038d (FUN_5e97_038d): after a city assault at (x, y). With the flag word (3c04:0x11e) and the current
   side's quest record (12-byte records at 3c04:0x1103: +0 active word, +2 kind 4 or 5, +4 army number, +6 city)
   all set, it looks the army's far pointer (offset 0x8880 + 22 * number, segment armiesSegment) up in the list
   at ds:0x42c6 (count byte ds:0x42c4, 4 bytes each). When it is there and the city at (x, y) is the record's
   city, it counts the event (scenario word +0x4a) and sets scenario word +0x46 to -1, then calls assaultConquest
   (kind 5 only, with the city and 1) and checkQuest (kind 2 for 5, 4 for 4). scenario is the block the far
   pointer ds:0x40ee points at. */
void w2c_questCheckAfterCityAssault(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *currentSide,
                                    const uint8_t *sideQuests, const uint8_t *listCount, const uint8_t *list,
                                    uint16_t armiesSegment, uint8_t *scenario)
{
    uint16_t record = (uint16_t)(word16(currentSide, 0) * 12);
    int16_t found = 0;
    if (word16(flag, 0) == 0 || word16(sideQuests, record) == 0)
        return;
    uint16_t wanted = (uint16_t)(word16(sideQuests, (uint16_t)(record + 4)) * 0x16 + 0x8880);
    uint16_t n = (uint16_t)(int16_t)(int8_t)listCount[0];
    for (;;) {
        uint16_t old = n--;
        if (old == 0)
            break;
        uint16_t at = (uint16_t)(n << 2);
        if (word16(list, (uint16_t)(at + 2)) == armiesSegment && word16(list, at) == wanted)
            found = 1;
    }
    if (!found)
        return;
    int16_t kind = (int16_t)word16(sideQuests, (uint16_t)(record + 2));
    if (kind != 4 && kind != 5)
        return;
    int16_t city = W2C_CALL(w2c_cityAtTileBlocks)(x, y);
    if ((int16_t)word16(sideQuests, (uint16_t)(record + 6)) != city)
        return;
    put16(scenario, 0x4a, (uint16_t)(word16(scenario, 0x4a) + 1));
    put16(scenario, 0x46, 0xffff);
    if (kind == 5) {
        W2C_CALL(w2c_assaultConquestBlocks)(city, 1);
        W2C_CALL(w2c_checkQuestBlocks)(2, 0, 0, 0, 0);
    } else {
        W2C_CALL(w2c_checkQuestBlocks)(4, 0, 0, 0, 0);
    }
}

/* 1.02 513d:1c1d (FUN_513d_1c1d): for each of the 8 sides, finds the city at the side's start point (side records
   of 0x14 bytes at 3c04:0x185, x at +4, y at +6) and gives it one more producible unit type in its last empty
   slot (record bytes +0x16..+0x19, negative = empty; slot 3 when none is empty). Types are drawn with dice(1,28,-1)
   until one is not 5, has a zero first byte in the type flag table (6-byte rows at ds:0x45c8), is not already in
   the city's slots and has a record (62 bytes, word 0 = the type, at the locked army-type table) whose word at +0x16
   is at least 5; after 40 draws that pass the first two tests nothing is stored. Armytype_lookup (7087:14ac) is
   done in place: it locks the army-type handle (ds:0xe88) into the far pointer ds:0x447c and leaves the record. */
void w2c_grantCapitalUnitType(W2cRandom *r, const uint8_t *sides, uint8_t *cities, const uint8_t *typeFlags,
                              uint8_t **typeHandle, uint8_t **typePointer)
{
    (void)r;
    for (int16_t side = 0; side < 8; side++) {
        uint16_t at = (uint16_t)(side * 0x14);
        int16_t city = W2C_CALL(w2c_cityAtTileBlocks)((int16_t)word16(sides, (uint16_t)(at + 4)),
                                                      (int16_t)word16(sides, (uint16_t)(at + 6)));
        if (city < 0)
            continue;
        uint8_t *slots = cities + (uint16_t)(city * 0x41 + 0x16);
        int16_t slot = 3, count = 0, type = 0;
        for (int16_t i = 3; i >= 0; i--) {
            if ((int8_t)slots[i] < 0) {
                slot = i;
                break;
            }
        }
        while (count < 0x28) {
            type = W2C_ROLL(r, 1, 0x1c, -1);
            if (type == 5 || typeFlags[(uint16_t)(type * 6)] != 0)
                continue;
            count++;
            int16_t present = 0;
            for (int16_t i = 0; i < 4; i++) {
                if ((int8_t)slots[i] == type) {
                    present = 1;
                    break;
                }
            }
            if (present)
                continue;
            *typePointer = *typeHandle;
            const uint8_t *row = NULL;
            for (int16_t i = 0; i < 0x1d && row == NULL; i++)
                if ((int16_t)word16(*typePointer, (uint16_t)(i * 0x3e)) == type)
                    row = *typePointer + i * 0x3e;
            if (row != NULL && (int16_t)word16(row, 0x16) >= 5)
                break;
        }
        if (count < 0x28)
            slots[slot] = (uint8_t)type;
    }
}
