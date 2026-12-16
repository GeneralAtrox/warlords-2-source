/* Lane 2, worker d: the computer's explore, special-task and quest-city orders and the group disbanding of
   Warlords II Classic 1.02 in block form (computer_explore_quest.h). Every branch follows the 1.02 instructions. */
#include "computer_explore_quest.h"

#include <stdio.h>
#include <string.h>

#include "pilot_aa2.h"
#include "pilot_aa3.h"
#include "pilot_aa4.h"
#include "pilot_p.h"
#include "pilot_y.h"

/* Hooks defined elsewhere: 828e:0000 refresh_map_owners (pilot_ab3c.c). The others come from the pilot headers:
   5ca7:015e and 5ca7:10a1 (pilot_aa4.h), 623c:12c9 (pilot_aa4.h), 623c:13b2 (pilot_aa3.h), 8611:006c
   (pilot_aa2.h), 623c:15c5 (pilot_xh.h), 623c:0ae7 (pilot_v.h), 1a8b:0001 and 8065:225b (pilot_r.h). */
W2C_CALLEE(void, w2c_refreshMapOwnersBlocksab3, (void));

/* Original callees first reached here. */
W2C_CALLEE_HOOK(int16_t, w2c_aiSendHeroPartyL2, (int16_t *party))                       /* 5ad0:11a6 */
W2C_CALLEE_HOOK(void, w2c_showObservedAiFocusL2, (uint8_t *text, int16_t x, int16_t y)) /* 623c:170c */
W2C_CALLEE_HOOK(int16_t, w2c_sprintfL2, (uint8_t *out, const uint8_t *format, int16_t a, int16_t b, int16_t c,
                                         int16_t d))                                    /* 1000:4944 sprintf */

#ifndef W2C_COMPARE
/* Game builds: the C library formats the debug line the original's sprintf does (four %d fields). */
int16_t w2c_sprintfL2(uint8_t *out, const uint8_t *format, int16_t a, int16_t b, int16_t c, int16_t d)
{
    return (int16_t)sprintf((char *)out, (const char *)format, a, b, c, d);
}
#endif

enum { ARMY = 0x16, ARMY_BASE = 0x8880, ARMY_SEG = 0x1e1d, CITY = 0x41, HERO = 0x1c, LIST_BYTES = 16 };

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* The original's list is a stack array; the scratch block that stands for it is left zero. */
static int16_t clearList(int16_t *list, int16_t result)
{
    memset(list, 0, LIST_BYTES);
    return result;
}

/* 1.02 5ca7:10a1 (redraw square): x is checked against the view's columns (3c04:0x177 .. 0x17b), y against its
   rows (3c04:0x175 .. 0x179), all signed. A computer side (word 3c04:0xd0 + 2 * side is 1) whose observe word
   (3c04:0x147 + 2 * side) is 0 never redraws. */
void w2c_centerOnObservedAiMove(int16_t x, int16_t y, const uint8_t *side, const uint8_t *observe,
                                const uint8_t *types, const uint8_t *view)
{
    uint16_t at = (uint16_t)(word16(side, 0) * 2);

    if (word16(observe, at) == 0 && word16(types, at) == 1)
        return;
    if ((int16_t)word16(view, 2) > x || (int16_t)word16(view, 6) < x || (int16_t)word16(view, 0) > y ||
        (int16_t)word16(view, 4) < y)
        return;
    W2C_CALL(w2c_redrawBoardBlocksaa2)();
}

/* 1.02 5ca7:0000 (W3 Aiclean.cpp:518 DisbandCurrentGroup): for each of the eight far pointers of `group`
   (ds:0x5e3e), first to last, that is not null: the army it points at is looked up among the first armyCount
   records, last first (-1 when none matches), its square is noted and, when found, it is removed (5ca7:015e, no
   redraw); the pointer is cleared. Then the hero and leader pointers (group +0x20, +0x24) are cleared, the last
   noted square is redrawn (5ca7:10a1) when `redraw` is set and one was noted, and the map owners are refreshed
   (828e:0000). */
void w2c_disbandCurrentGroup(int16_t redraw, uint8_t *group, const uint8_t *armyCount, const uint8_t *armies)
{
    int16_t x = -1, y = -1;

    for (int16_t i = 0; i < 8; i++) {
        uint8_t *slot = group + i * 4;
        uint16_t offset = word16(slot, 0), segment = word16(slot, 2);
        int16_t k = (int16_t)word16(armyCount, 0);
        const uint8_t *army;

        if ((offset | segment) == 0)
            continue;
        while (k-- != 0) {
            if (segment == ARMY_SEG && offset == (uint16_t)(k * ARMY + ARMY_BASE))
                break;
        }
        army = armies + (uint16_t)(offset - ARMY_BASE);
        x = (int16_t)word16(army, 0);
        y = (int16_t)word16(army, 2);
        if (k != -1)
            W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(k, 0);
        put16(slot, 2, 0);
        put16(slot, 0, 0);
    }
    memset(group + 0x20, 0, 8);
    if (redraw != 0 && x != -1)
        W2C_CALL(w2c_redrawArmyTileBlocksaa4)(x, y);
    W2C_CALL(w2c_refreshMapOwnersBlocksab3)();
}

/* 1.02 5ca7:00ca (W3 Aiclean.cpp:544 DisbandGroup): removes each army of `list` that is not -1, last entry first
   (5ca7:015e, no redraw), noting its square; then as w2c_disbandCurrentGroup redraws and refreshes. */
void w2c_disbandGroup(const int16_t *list, int16_t redraw, const uint8_t *armies)
{
    int16_t x = -1, y = -1;

    for (int16_t i = 8; i-- != 0;) {
        const uint8_t *army;

        if (list[i] == -1)
            continue;
        army = armies + (uint16_t)(list[i] * ARMY);
        x = (int16_t)word16(army, 0);
        y = (int16_t)word16(army, 2);
        W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(list[i], 0);
    }
    if (redraw != 0 && x != -1)
        W2C_CALL(w2c_redrawArmyTileBlocksaa4)(x, y);
    W2C_CALL(w2c_refreshMapOwnersBlocksab3)();
}

/* 1.02 5ad0:10e3 (ai_phase_specials; W3 Aiclean.cpp:83 cleanUpCityPhase): for each city, last first, owned by the
   side (record byte +0x15 against the low byte of `side`) whose AI flag byte (ai +0x11e + city) has bit 5 and
   whose AI task byte (ai +0x56 + city) is not 7: the side's armies with order 0 on the square right of the city's
   corner are collected (623c:13b2) and, when there are any, sent as a hero party (5ad0:11a6). When that answers
   1 and the city is not building (623c:0fd5, the proven w2c_cityIsBuildingBlock), the task byte becomes 0xd. */
void w2c_aiSpecialTasksPhase(int16_t *list, const uint8_t *side, const uint8_t *cities, uint8_t *ai)
{
    for (int16_t city = (int16_t)word16(cities, 0); city-- != 0;) {
        const uint8_t *record = cities + 2 + (uint16_t)(city * CITY);

        if (record[0x15] != side[0])
            continue;
        if ((ai[(uint16_t)(city + 0x11e)] & 0x20) == 0 || ai[(uint16_t)(city + 0x56)] == 7)
            continue;
        if (W2C_CALL(w2c_collectStackBlocksaa3)((int16_t)(word16(record, 0) + 1), (int16_t)word16(record, 2),
                                                (uint8_t *)list, 0, 0, 0) == 0)
            continue;
        if (W2C_CALL(w2c_aiSendHeroPartyL2)(list) == 1 && w2c_cityIsBuildingBlock(city, cities + 2) == 0)
            ai[(uint16_t)(city + 0x56)] = 0xd;
    }
    clearList(list, 0);
}

/* 1.02 5ad0:0458 (ai_phase_move_explore; W3 aiexplore.cpp:57 doExplorePhase): for each army, last first, of the
   side (owner byte +5) on the map (x not -1) with flag 0x100 (word +0xc): the flag is cleared and, for a hero
   (type +4 is 0x1c), the armies on its square with its order (high and low nibble of +0xe) are collected
   (623c:13b2) and sent as a hero party (5ad0:11a6) while there are any and the hero has 3 moves (+7) or more.
   It repeats while the party answers neither 0 nor 1, unless the hero stayed on its square with fewer moves
   left than its base moves (+6). */
void w2c_aiExplorePhase(int16_t *list, const uint8_t *side, const uint8_t *armyCount, uint8_t *armies)
{
    for (int16_t k = (int16_t)word16(armyCount, 0); k-- != 0;) {
        uint8_t *army = armies + (uint16_t)(k * ARMY);
        int16_t again = 1;

        if (army[5] != side[0] || (int16_t)word16(army, 0) == -1 || (word16(army, 0xc) & 0x100) == 0)
            continue;
        put16(army, 0xc, (uint16_t)(word16(army, 0xc) & 0xfeff));
        if (army[4] != HERO)
            continue;
        do {
            int16_t oldX, oldY, sent;

            if (W2C_CALL(w2c_collectStackBlocksaa3)((int16_t)word16(army, 0), (int16_t)word16(army, 2),
                                                    (uint8_t *)list, (int16_t)((army[0xe] >> 4) & 7),
                                                    (int16_t)(army[0xe] & 0xf), 0) == 0)
                break;
            if ((int8_t)army[7] < 3)
                break;
            oldX = (int16_t)word16(army, 0);
            oldY = (int16_t)word16(army, 2);
            sent = W2C_CALL(w2c_aiSendHeroPartyL2)(list);
            if (sent == 0 || sent == 1)
                again = 0;
            if ((int16_t)word16(army, 0) == oldX && (int16_t)word16(army, 2) == oldY &&
                (int8_t)army[7] < (int8_t)army[6])
                break;
        } while (again != 0);
    }
    clearList(list, 0);
}

/* 1.02 6087:0cf3 (auto_str_quest_city_going_dist; W3 aiquest.cpp:620 carryOutHardQuest): the hero heroes[slot]
   goes for its side's quest city (12-byte quest records at 3c04:0x1103: kind word +2, city word +6) when the kind
   is 4 or 5 and the city's AI flag byte (ai +0x11e + city) lacks bit 0. Its square must hold at least one army
   (623c:12c9, 8 moves or more), or two from turn 8 on (8065:225b) unless the city is neutral (+0x15 is 0xf).
   Unless the hero already marches on that city (order nibble 1, +0xf >> 1 the city), the city's estimated
   attack (623c:15c5) must reach 75. Then the debug line "Quest city %d GOING !! dist %d, status %d bonus %d"
   (ds:0x993 into ds:0x5c88; scan is ds:0x5dfa) is shown (623c:170c), the stack ordered to the city (623c:0ae7)
   and marched to the leader's (ds:0x5e62) destination (1a8b:0001); 1 is returned. On the direct path the
   original prints its never-written distance local; the rebuild prints 0 there. */
int16_t w2c_issueComputerQuestCityOrder(int16_t slot, const int16_t *heroes, int16_t *list, const uint8_t *side,
                                        const uint8_t *quests, const uint8_t *cities, const uint8_t *ai,
                                        const uint8_t *armies, const uint8_t *scan, uint8_t *text,
                                        const uint8_t *format, uint8_t **leader)
{
    int16_t hero = heroes[slot], city, cityX, cityY, x, y, need, distance = 0;
    uint16_t quest = (uint16_t)(word16(side, 0) * 12);
    const uint8_t *army = armies + (uint16_t)(hero * ARMY), *record;

    if (word16(quests, (uint16_t)(quest + 2)) != 4 && word16(quests, (uint16_t)(quest + 2)) != 5)
        return 0;
    city = (int16_t)word16(quests, (uint16_t)(quest + 6));
    record = cities + 2 + (uint16_t)(city * CITY);
    cityX = (int16_t)word16(record, 0);
    cityY = (int16_t)word16(record, 2);
    if (ai[(uint16_t)(city + 0x11e)] & 1)
        return 0;
    need = (record[0x15] == 0xf || W2C_CALL(w2c_gameTurnNumberBlocks)() < 8) ? 1 : 2;
    x = (int16_t)word16(army, 0);
    y = (int16_t)word16(army, 2);
    if (W2C_CALL(w2c_collectStackAtTileBlocksaa4)(x, y, list, 8) < need)
        return clearList(list, 0);
    if ((army[0xe] & 0xf) != 1 || ((army[0xf] >> 1) & 0x7f) != city) {
        distance = w2c_mapDistance(cityX, cityY, x, y);
        if (W2C_CALL(w2c_estimateCityAttackBlocks)(cityX, cityY) < 0x4b)
            return clearList(list, 0);
    }
    W2C_CALL(w2c_sprintfL2)(text, format, (int16_t)(city + 1), distance, (int16_t)word16(scan, 2),
                            (int16_t)word16(scan, 0));
    W2C_CALL(w2c_showObservedAiFocusL2)(text, x, y);
    W2C_CALL(w2c_issueCityOrderBlocks)(list, 1, city, 0);
    W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)word16(*leader, 0x12), (int16_t)word16(*leader, 0x14), 0);
    return clearList(list, 1);
}
