#include "pilot_x5.h"
#include "image_bridge.h"
#include <string.h>

#include "pilot_c.h"
#include "groups.h"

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
    W2cBridge *b = w2c_bridgeReset();
    W2cSelectedArmy live;
    w2c_bridgeCitiesRawIn(b, 6, cities);
    w2c_bridgeSitesRawIn(b, 6, sites);
    for (int i = 0; i < 6; ++i) {
        b->items[i].x = w2c_bridgeWord(items, (unsigned)(29 * i));
        b->items[i].y = w2c_bridgeWord(items, (unsigned)(29 * i + 2));
    }
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeArmyIn(&live, army);
    w2c_setArmyOrderTarget(&b->turn, &live, order, target);
    w2c_bridgeArmyOut(&live, army);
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

/* 1.02 89e0:17e7 (arrangeGroupPortraits): the live w2c_arrangeGroupPortraits. The group panel (block panel at
   ds:0x6830) has the first selected row (word +0), the border words (+2), selected words (+0x12), group words
   (+0x22), each for rows 0..count-1 (ds:0x30f6), and a far army pointer per row (+0x32, 4 each, segment 0x1e1d).
   The grades are the table at 3c04:0x60b (nine rows of 29 types), read for the current side (ds:0x110). */
void w2c_arrangeGroupPortraitsBlock(int16_t sort, const uint8_t *count, const uint8_t *side,
                                    const uint8_t *types, uint8_t *panel, const uint8_t *armies)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cGroupPanel p;
    memset(&p, 0, sizeof(p));
    w2c_bridgeArmiesIn(b, 8, armies);
    b->world.strength = (const int8_t *)types;
    b->rules.current_side = (int16_t)word16(side, 0);
    p.count = (int16_t)word16(count, 0);
    p.first_selected = (int16_t)word16(panel, 0);
    for (int i = 0; i < 8; ++i) {
        p.army[i] = word16(panel, (uint16_t)(0x32 + 4 * i)) || word16(panel, (uint16_t)(0x34 + 4 * i))
                        ? &b->armies[armyOffset(panel + 0x32 + 4 * i) / W2C_BRIDGE_ARMY]
                        : NULL;
        p.border[i] = (int16_t)word16(panel, (uint16_t)(2 + 2 * i));
        p.selected[i] = (int16_t)word16(panel, (uint16_t)(0x12 + 2 * i));
        p.group[i] = (int16_t)word16(panel, (uint16_t)(0x22 + 2 * i));
    }
    w2c_arrangeGroupPortraits(&b->turn, &p, sort);
    put16(panel, 0, (uint16_t)p.first_selected);
    for (int i = 0; i < 8; ++i) {
        put16(panel, (uint16_t)(0x32 + 4 * i), p.army[i] ? w2c_bridgeArmyOffset(b, p.army[i]) : 0);
        put16(panel, (uint16_t)(2 + 2 * i), (uint16_t)p.border[i]);
        put16(panel, (uint16_t)(0x12 + 2 * i), (uint16_t)p.selected[i]);
        put16(panel, (uint16_t)(0x22 + 2 * i), (uint16_t)p.group[i]);
    }
}

/* 1.02 8c07:05c4 (nextComputerArmy): of the armies (22-byte records from ds 1e1d:0x8880, count at ds:0x181) with
   x >= 0, side byte (+5) the current side ds:0x110, flag bit 1 set and bits 0x40 and 0x200 clear, picks the
   nearest to the cell in ds:0x3250 / 0x3252 (|dx| + |dy|, 0x2328 when zero; the highest index among equals),
   moves the cell onto it and returns the offset 0x8880 + 22i of the record, or 0 when none. */
uint16_t w2c_nextComputerArmyBlock(const uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                   uint8_t *selection)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int16_t count = w2c_bridgeWord(armyCount, 0);
    W2cSelectedArmy *found;
    w2c_bridgeArmiesIn(g->b, count > 8 ? 8 : count, armies);
    g->b->world.army_count = count;
    g->b->rules.current_side = w2c_bridgeWord(side, 0);
    g->ai.last_army = w2c_bridgePoint(selection, 0);
    found = w2c_nextComputerArmy(&g->b->turn);
    w2c_bridgePutPoint(selection, 0, g->ai.last_army);
    return found ? w2c_bridgeArmyOffset(g->b, found) : 0;
}

/* 1.02 8c07:0955 (activateSelectedArmies): state is the block at ds:0x5dfe: the selected list ds:0x5e3e at +0x40
   (8 far pointers), the hero pointer ds:0x5e5e at +0x60 and the current army ds:0x5e62 at +0x64. ds:0x2bda
   (activeMode) becomes mode when the second list pointer (ds:0x5e42) is set, else 0; the hero pointer is
   cleared. Mode 0 marks the current army with flag bit 1 and makes it the hero when its type byte +4 is 0x1c;
   any other mode does that for each set list pointer, last to first (the earliest with type 0x1c wins).
   Returns 1. */
static W2cSelectedArmy *x5Listed(W2cBridge *b, const uint8_t *far)
{
    uint16_t offset = word16(far, 0);
    if (offset == 0 && word16(far, 2) == 0)
        return NULL;
    return &b->armies[(uint16_t)(offset - 0x8880) / W2C_BRIDGE_ARMY];
}

int16_t w2c_activateSelectedArmiesBlock(int16_t mode, uint8_t *activeMode, uint8_t *state, uint8_t *armies)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cSelection *s = &b->selection;
    int16_t result;
    w2c_bridgeArmiesIn(b, 8, armies);
    for (int i = 0; i < 8; ++i)
        s->armies[i] = x5Listed(b, state + 0x40 + 4 * i);
    s->leader = x5Listed(b, state + 0x64);
    b->turn.selected_hero = x5Listed(b, state + 0x60);
    s->multiple = w2c_bridgeWord(activeMode, 0);
    result = (int16_t)w2c_activateSelectedArmies(&b->turn, mode);
    w2c_bridgeArmiesOut(b, 8, armies);
    w2c_bridgePut(activeMode, 0, s->multiple);
    put16(state, 0x60, b->turn.selected_hero ? w2c_bridgeArmyOffset(b, b->turn.selected_hero) : 0);
    put16(state, 0x62, b->turn.selected_hero ? 0x1e1d : 0);
    return result;
}
