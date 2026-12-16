#include "pilot_x5.h"
#include "computer.h"
#include "image_bridge.h"

#include "pilot_c.h"
#include "pilot_q.h"
#include "pilot_h.h"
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

/* Writes the far pointer to army record i (segment 0x1e1d) into a block slot. */
static void putArmyPointer(uint8_t *slot, uint16_t i)
{
    put16(slot, 0, (uint16_t)(i * 0x16 + 0x8880));
    put16(slot, 2, 0x1e1d);
}

/* 1.02 623c:0ae7 (issue_city_order): gives the armies of party (8 words, -1 = empty) an order. state is the block at
   ds:0x5dfe (selected list ds:0x5e3e at +0x40, current army ds:0x5e62 at +0x64). Returns 0 when the party is
   empty. Else, with more than one army, takes a free group number from 1b62:0cde. For each slot the list
   pointer becomes the army's (or null for -1) and the current army becomes the one whose grade (the byte
   [type] of the 1b62:0024 table for the current side, types) is highest, first on ties. When kind is not -1
   the army gets kind in the low nibble of +0xe, (index & 0x7f) << 1 in the bits above bit 0 of +0xf and the
   group number in +0x11, and 623c:0c7e sets its destination. Flag bits 0x80 and 0x20 of +0xc are cleared and
   flags are or-ed in. The stack movement mode (1c8c:0529) runs last; returns 1. */
int16_t w2c_issueRosterOrderBlock(const int16_t *party, int16_t kind, int16_t index, int16_t flags,
                                  const uint8_t *side, const uint8_t *types, uint8_t *armies,
                                  const uint8_t *cities, const uint8_t *items, const uint8_t *sites,
                                  uint8_t *state, const uint8_t *armyCount, const uint8_t *levels,
                                  const uint8_t *units, uint8_t *modes, uint8_t *multiple, uint8_t *preview)
{
    /* modes is ds:0x5dfa (bonus, status), multiple ds:0x2bda and preview ds:0x2ea6 (route count, cursor, affordable
       steps), all set by the stack movement mode. */
    W2cBridge *b = w2c_bridgeReset();
    W2cSelection *s = &b->selection;
    int roster[8];
    int16_t result;
    w2c_bridgeCitiesRawIn(b, 6, cities);
    w2c_bridgeSitesRawIn(b, 6, sites);
    for (int i = 0; i < 6; ++i) {
        b->items[i].x = w2c_bridgeWord(items, (unsigned)(29 * i));
        b->items[i].y = w2c_bridgeWord(items, (unsigned)(29 * i + 2));
    }
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeArmiesIn(b, 8, armies);
    b->world.army_count = w2c_bridgeWord(armyCount, 0);
    b->world.strength = (const int8_t *)types;
    w2c_bridgeWords8(b->turn.levels, levels);
    w2c_bridgeTraitsIn(b, units);
    s->leader = &b->armies[armyOffset(state + 0x64) / W2C_BRIDGE_ARMY];
    for (int i = 0; i < 8; ++i)
        roster[i] = party[i];
    result = (int16_t)w2c_issueRosterOrder(&b->turn, roster, 8, kind, index, (uint16_t)flags);
    w2c_bridgeArmiesOut(b, 8, armies);
    if (result == 0)
        return 0;
    for (int i = 0; i < 8; ++i) {
        if (s->armies[i])
            putArmyPointer(state + 0x40 + 4 * i, (uint16_t)(s->armies[i] - b->armies));
        else
            put16(state, (uint16_t)(0x40 + 4 * i), 0), put16(state, (uint16_t)(0x42 + 4 * i), 0);
    }
    putArmyPointer(state + 0x64, (uint16_t)(s->leader - b->armies));
    if (b->turn.selected_hero)
        putArmyPointer(state + 0x60, (uint16_t)(b->turn.selected_hero - b->armies));
    else
        put16(state, 0x60, 0), put16(state, 0x62, 0);
    put16(state, 0, (uint16_t)b->world.group_count);
    put16(state, 2, (uint16_t)s->group_movement_points);
    put16(modes, 0, (uint16_t)s->bonus);
    put16(modes, 2, (uint16_t)s->status);
    put16(multiple, 0, (uint16_t)s->multiple);
    put16(preview, 0, (uint16_t)s->preview.count);
    put16(preview, 2, (uint16_t)s->preview.cursor);
    put16(preview, 4, (uint16_t)s->preview.affordable);
    return result;
}

/* 1.02 89e0:0d30 (build_tile_army_group_list): fills the group panel (block panel at ds:0x6830, its row count ds:0x30f6)
   from the armies on the current army's tile. twoMarked is the word ds:0x2bda, state the block at ds:0x5dfe
   (count +0, tile list ds:0x5e1e +0x20, selected list +0x40, current army +0x64). With ds:0x2bda zero the
   selection is just the current army (count 1). 1b62:007d lists the armies on the tile into state +0x20 and
   1b62:09ec ranks them. Each row i gets rank (a new rank for each row except one that shares a non-zero group
   byte +0x11 with the row above, which gets mark -1), the list pointer, and group word 1 when its pointer is in
   the selected list. Unused rows (up to 8) get group 0, rank -1, mark -1 and a null pointer. Then the panel
   is arranged without sorting (89e0:17e7). */
void w2c_openGroupPanelBlock(const uint8_t *twoMarked, uint8_t *state, uint8_t *panel, uint8_t *panelCount,
                             const uint8_t *side, const uint8_t *types, uint8_t *armies)
{
    int16_t rank = -1;
    int16_t previous = -1;
    int16_t count;
    int16_t i;
    uint16_t current;

    if (word16(twoMarked, 0) == 0) {
        put16(state, 0, 1);
        for (i = 0; i < 4; i++)
            state[0x40 + i] = state[0x64 + i];
    }
    current = armyOffset(state + 0x64);
    W2C_CALL(w2c_armiesAtTileBlocksx5)((int16_t)word16(armies, current), (int16_t)word16(armies, (uint16_t)(current + 2)),
                                       &count);
    w2c_sortStackArmyListByRankBlock(count, 0, state, twoMarked, armies, types);
    for (i = 0; i < count; i++) {
        const uint8_t *entry = state + 0x20 + 4 * i;
        int16_t selected = 0;
        int16_t group;
        int16_t k;

        for (k = 0; k < (int16_t)word16(state, 0); k++) {
            if (word16(state, (uint16_t)(0x40 + 4 * k)) == word16(entry, 0) &&
                word16(state, (uint16_t)(0x42 + 4 * k)) == word16(entry, 2)) {
                selected = 1;
                break;
            }
        }
        group = armies[(uint16_t)(armyOffset(entry) + 0x11)];
        if (previous == group && group != 0 && rank >= 0) {
            put16(panel, (uint16_t)(2 + 2 * i), 0xffff);
        } else {
            put16(panel, (uint16_t)(2 + 2 * i), 0);
            rank++;
        }
        put16(panel, (uint16_t)(0x22 + 2 * i), (uint16_t)rank);
        for (k = 0; k < 4; k++)
            panel[0x32 + 4 * i + k] = entry[k];
        put16(panel, (uint16_t)(0x12 + 2 * i), (uint16_t)selected);
        previous = group;
    }
    for (i = count; i < 8; i++) {
        put16(panel, (uint16_t)(0x12 + 2 * i), 0);
        put16(panel, (uint16_t)(0x22 + 2 * i), 0xffff);
        put16(panel, (uint16_t)(2 + 2 * i), 0xffff);
        put16(panel, (uint16_t)(0x32 + 4 * i), 0);
        put16(panel, (uint16_t)(0x34 + 4 * i), 0);
    }
    put16(panelCount, 0, (uint16_t)count);
    w2c_arrangeGroupPortraitsBlock(0, panelCount, side, types, panel, armies);
}

/* 1.02 5ad0:15c3 (handle_site_search): the hero (army index hero) has marched to a site (index site, 0x1f-byte
   records at ds:0x811, kind byte +0x18). Returns 0 when the hero is not on the site cell (word +0 / +2) or its
   byte +7 is 0; 2 when the map cell (word pairs of 0xe0 per row from 1e1d:0, class table cls at ds:0x710 must say
   0xb) is not a site cell, or a non-kind-1 site has the cell's bit 6 set. Else the current army (state +0x64)
   becomes the hero, the site search (6536:0000) runs and, for a kind 1 site with ds:0x11e set and the side's word
   (table1103, 12 bytes a side) zero, quest assignment (4976:0d7a, 1). A hero not of type 0x1c ends with 0.
   Otherwise bit 0x40 is cleared on every selected army (count ds:0x5dfe), and with ds:0x124 set and a kind 5
   site every army of the current side with the low nibble of +0xe zero, a set flag in table45c8 (6 bytes a
   type) and the site's cell gets bit 0x20 and marches to the target (57ea:0e4b, army, -1). Returns 2. */
int16_t w2c_visitRuinAfterMarchBlock(int16_t hero, int16_t site, const uint8_t *sites, uint8_t *armies,
                                     const uint8_t *map, const uint8_t *cls, uint8_t *state,
                                     const uint8_t *side, const uint8_t *armyCount, const uint8_t *flag11e,
                                     const uint8_t *flag124, const uint8_t *table1103,
                                     const uint8_t *table45c8)
{
    const uint8_t *place = sites + (uint16_t)(site * 0x1f);
    int16_t x = (int16_t)word16(place, 0);
    int16_t y = (int16_t)word16(place, 2);
    uint8_t *army = armies + (uint16_t)(hero * 0x16);
    uint16_t cell;
    int16_t i;

    if ((int16_t)word16(army, 0) != x || (int16_t)word16(army, 2) != y || (int8_t)army[7] == 0)
        return 0;
    cell = (uint16_t)(y * 0xe0 + x * 2);
    if (cls[map[cell]] != 0xb)
        return 2;
    if (place[0x18] != 1 && ((map[(uint16_t)(cell + 1)] >> 6) & 1))
        return 2;
    putArmyPointer(state + 0x64, (uint16_t)hero);
    W2C_CALL(w2c_siteSearchBlocks)();
    if (place[0x18] == 1 && word16(flag11e, 0) != 0 &&
        word16(table1103, (uint16_t)(word16(side, 0) * 12)) == 0)
        W2C_CALL(w2c_questAssignBlocks)(1);
    if (army[4] != 0x1c)
        return 0;
    for (i = 0; i < (int16_t)word16(state, 0); i++) {
        const uint8_t *slot = state + 0x40 + 4 * i;

        if (word16(slot, 0) != 0 || word16(slot, 2) != 0) {
            uint16_t flagsAt = (uint16_t)(armyOffset(slot) + 0xc);

            put16(armies, flagsAt, (uint16_t)(word16(armies, flagsAt) & 0xffbf));
        }
    }
    if (word16(flag124, 0) == 0 || place[0x18] != 5)
        return 2;
    for (i = (int16_t)word16(armyCount, 0); i != 0;) {
        uint8_t *other;

        i--;
        other = armies + (uint16_t)(i * 0x16);
        if (other[5] != (uint8_t)word16(side, 0) || (other[0xe] & 0xf) != 0)
            continue;
        if (table45c8[(uint16_t)((int8_t)other[4] * 6)] == 0)
            continue;
        if ((int16_t)word16(other, 0) == x && (int16_t)word16(other, 2) == y) {
            put16(other, 0xc, (uint16_t)(word16(other, 0xc) | 0x20));
            W2C_CALL(w2c_marchArmyToTargetBlocks)(i, -1);
        }
    }
    return 2;
}
