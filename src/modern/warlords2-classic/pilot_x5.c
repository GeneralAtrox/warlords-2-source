#include "pilot_x5.h"

#include "pilot_c.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 623c:0c7e (setArmyOrderTarget): sets the army's destination words (+0x12, +0x14) for an order.
   Order 1 is a city (records of 0x41 at ds:0x157d, side byte at +0x15; a city of the current side ds:0x110 is
   entered by one cell, another is approached with stepCellsTowardLimits from the army's cell), 2 an item
   (0x1d at ds:0xd02), 3 a site (0x1f at ds:0x811); order 4 does nothing; any other order, or a -1
   coordinate, keeps the army's own cell. */
void w2c_setArmyOrderTargetBlock(uint8_t *army, int16_t order, int16_t target, const uint8_t *side,
                                 const uint8_t *cities, const uint8_t *items, const uint8_t *sites)
{
    int16_t x = -1;
    int16_t y = -1;

    if (order == 4)
        return;
    if (order == 1) {
        const uint8_t *city = cities + (uint16_t)(target * 0x41);
        x = (int16_t)word16(city, 0);
        y = (int16_t)word16(city, 2);
        if ((int8_t)city[0x15] == (int16_t)word16(side, 0)) {
            x++;
            y++;
        } else {
            w2c_stepCellsTowardLimits((int16_t)word16(army, 0), (int16_t)word16(army, 2), &x, &y);
        }
    } else if (order == 2) {
        const uint8_t *item = items + (uint16_t)(target * 0x1d);
        x = (int16_t)word16(item, 0);
        y = (int16_t)word16(item, 2);
    } else if (order == 3) {
        const uint8_t *site = sites + (uint16_t)(target * 0x1f);
        x = (int16_t)word16(site, 0);
        y = (int16_t)word16(site, 2);
    }
    put16(army, 0x12, x == -1 ? word16(army, 0) : (uint16_t)x);
    put16(army, 0x14, y == -1 ? word16(army, 2) : (uint16_t)y);
}

/* 1.02 623c:15c5 (estimateComputerCityAttack): runs the simulated attack on (x, y) max(1, word ai+0x20)
   times (auto_ui_being_attacked, 67cc:124a, as the original), stores each returned far address in the
   dword ds:0x410a (lastResult), counts the runs whose result word +2 (block at ds:0x412c) is zero and
   returns that count * 100 / runs. ai is the block of the far pointer at ds:0x40ee. */
int16_t w2c_estimateComputerCityAttackBlock(int16_t x, int16_t y, const uint8_t *ai, uint8_t *lastResult,
                                            const uint8_t *result)
{
    int16_t wins = 0;
    int16_t runs = (int16_t)word16(ai, 0x20);

    if (runs < 1)
        runs = 1;
    for (int16_t left = runs; left != 0; left--) {
        uint32_t address = W2C_CALL(w2c_autoUiBeingAttackedBlocks)(x, y, 0);

        put16(lastResult, 0, (uint16_t)address);
        put16(lastResult, 2, (uint16_t)(address >> 16));
        if (word16(result, 2) == 0)
            wins++;
    }
    return (int16_t)((int16_t)(wins * 100) / runs);
}

static void swapWords(uint8_t *block, uint16_t at)
{
    uint16_t held = word16(block, at);

    put16(block, at, word16(block, (uint16_t)(at - 2)));
    put16(block, (uint16_t)(at - 2), held);
}

/* A far army pointer kept in a block as its offset word then segment word: the army record sits at
   armies + (offset - 0x8880). */
static uint16_t armyOffset(const uint8_t *pointer)
{
    return (uint16_t)(word16(pointer, 0) - 0x8880);
}

/* 1.02 89e0:17e7 (arrangeGroupPortraits): the group panel (block panel at ds:0x6830) has the picked row (word
   +0), the mark words (+2), group words (+0x12), rank words (+0x22), each for rows 0..count-1 (ds:0x30f6), and
   a far army pointer per row (+0x32, 4 each). With sort set, an insertion sort moves a row up past the row
   above while its rank is lower, or equal with a greater grade; the grade is byte [type] of the table
   1b62:0024 gives for the current side (types), type being the army byte +4. Then mark[0] = 0 and mark[i] = -1
   when rank[i] equals the rank above, else 0. picked becomes the first row with a group word when every row
   with a group word shares its rank and no other row does (that mark becomes 1), else -1. */
void w2c_arrangeGroupPortraitsBlock(int16_t sort, const uint8_t *count, const uint8_t *side,
                                    const uint8_t *types, uint8_t *panel, const uint8_t *armies)
{
    uint8_t *marks = panel + 2;
    uint8_t *groups = panel + 0x12;
    uint8_t *rank = panel + 0x22;
    uint8_t *rows = panel + 0x32;
    const uint8_t *table = types + (uint16_t)(w2c_armyTypeRecordOffset((int16_t)word16(side, 0)) - 0x60b);
    int16_t n = (int16_t)word16(count, 0);
    int16_t i;
    int16_t j;
    int16_t clean;

    if (sort != 0) {
        for (i = 1; i < n; i++) {
            for (j = i; j > 0; j--) {
                int16_t here = (int16_t)word16(rank, (uint16_t)(2 * j));
                int16_t above = (int16_t)word16(rank, (uint16_t)(2 * j - 2));
                int more = (int8_t)table[(int8_t)armies[(uint16_t)(armyOffset(rows + 4 * j) + 4)]] >
                           (int8_t)table[(int8_t)armies[(uint16_t)(armyOffset(rows + 4 * j - 4) + 4)]];
                uint8_t swapByte;

                if (!(here < above || (here == above && more)))
                    break;
                for (int16_t k = 0; k < 4; k++) {
                    swapByte = rows[4 * j + k];
                    rows[4 * j + k] = rows[4 * j - 4 + k];
                    rows[4 * j - 4 + k] = swapByte;
                }
                swapWords(rank, (uint16_t)(2 * j));
                swapWords(groups, (uint16_t)(2 * j));
            }
        }
    }
    put16(marks, 0, 0);
    for (i = 1; i < n; i++) {
        put16(marks, (uint16_t)(2 * i),
              word16(rank, (uint16_t)(2 * i)) == word16(rank, (uint16_t)(2 * i - 2)) ? 0xffff : 0);
    }
    clean = 0;
    for (i = 0; i < n; i++) {
        if (word16(groups, (uint16_t)(2 * i)) == 0)
            continue;
        clean = 1;
        for (j = 0; j < n; j++) {
            int inGroup = word16(groups, (uint16_t)(2 * j)) != 0;
            int sameRank = word16(rank, (uint16_t)(2 * j)) == word16(rank, (uint16_t)(2 * i));

            if (inGroup != sameRank)
                clean = 0;
        }
        break;
    }
    if (clean) {
        put16(panel, 0, (uint16_t)i);
        put16(marks, (uint16_t)(2 * i), 1);
    } else {
        put16(panel, 0, 0xffff);
    }
}

/* 1.02 8c07:05c4 (nextComputerArmy): of the armies (22-byte records from ds 1e1d:0x8880, count at ds:0x181) with
   x >= 0, side byte (+5) the current side ds:0x110, flag bit 1 set and bits 0x40 and 0x200 clear, picks the
   nearest to the cell in ds:0x3250 / 0x3252 (|dx| + |dy|, 0x2328 when zero; the highest index among equals),
   moves the cell onto it and returns the offset 0x8880 + 22i of the record, or 0 when none. */
uint16_t w2c_nextComputerArmyBlock(const uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                   uint8_t *selection)
{
    int16_t best = -1;
    int16_t bestDistance = 0x2710;
    int16_t i;

    for (i = (int16_t)word16(armyCount, 0); i != 0;) {
        const uint8_t *army;
        int16_t dx;
        int16_t dy;
        int16_t distance;
        uint16_t flags;

        i--;
        army = armies + (uint16_t)(i * 0x16);
        if (army[5] != (uint8_t)word16(side, 0))
            continue;
        if ((int16_t)word16(army, 0) < 0)
            continue;
        flags = word16(army, 0xc);
        if ((flags & 1) == 0 || (flags & 0x40) != 0)
            continue;
        dx = (int16_t)(word16(army, 0) - word16(selection, 0));
        dy = (int16_t)(word16(army, 2) - word16(selection, 2));
        distance = (int16_t)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
        if (distance == 0)
            distance = 0x2328;
        if ((flags & 0x200) != 0 || distance >= bestDistance)
            continue;
        best = i;
        bestDistance = distance;
    }
    if (best == -1)
        return 0;
    put16(selection, 0, word16(armies + (uint16_t)(best * 0x16), 0));
    put16(selection, 2, word16(armies + (uint16_t)(best * 0x16), 2));
    return (uint16_t)(0x8880 + best * 0x16);
}

/* 1.02 8c07:0955 (activateSelectedArmies): state is the block at ds:0x5dfe: the selected list ds:0x5e3e at +0x40
   (8 far pointers), the hero pointer ds:0x5e5e at +0x60 and the current army ds:0x5e62 at +0x64. ds:0x2bda
   (activeMode) becomes mode when the second list pointer (ds:0x5e42) is set, else 0; the hero pointer is
   cleared. Mode 0 marks the current army with flag bit 1 and makes it the hero when its type byte +4 is 0x1c;
   any other mode does that for each set list pointer, last to first (the earliest with type 0x1c wins).
   Returns 1. */
int16_t w2c_activateSelectedArmiesBlock(int16_t mode, uint8_t *activeMode, uint8_t *state, uint8_t *armies)
{
    uint8_t *list = state + 0x40;

    put16(activeMode, 0, word16(list, 4) == 0 && word16(list, 6) == 0 ? 0 : (uint16_t)mode);
    for (int16_t k = 0; k < 4; k++)
        state[0x60 + k] = 0;
    if (mode == 0) {
        armies[(uint16_t)(armyOffset(state + 0x64) + 0xc)] |= 1;
        if (armies[(uint16_t)(armyOffset(state + 0x64) + 4)] == 0x1c) {
            for (int16_t k = 0; k < 4; k++)
                state[0x60 + k] = state[0x64 + k];
        }
        return 1;
    }
    for (int16_t i = 7; i >= 0; i--) {
        const uint8_t *slot = list + 4 * i;

        if (word16(slot, 0) == 0 && word16(slot, 2) == 0)
            continue;
        armies[(uint16_t)(armyOffset(slot) + 0xc)] |= 1;
        if (armies[(uint16_t)(armyOffset(slot) + 4)] == 0x1c) {
            for (int16_t k = 0; k < 4; k++)
                state[0x60 + k] = slot[k];
        }
    }
    return 1;
}
