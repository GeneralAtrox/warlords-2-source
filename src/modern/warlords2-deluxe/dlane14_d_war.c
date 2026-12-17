#include "dlane14_d.h"

/* Offsets in the battle block, which starts at ds:0x8339. */
enum { B_DEFENDER_POWER = 0, B_ATTACKER_POWER = 8, B_ATTACKER = 0x19, B_DEFENDER = 0x1a, B_LOST = 0x4b,
       B_DEFENDER_TYPES = 0x93, B_ATTACKER_TYPES = 0x9b, B_DEFENDER_COUNT = 0x10b, B_ATTACKER_COUNT = 0x10c,
       B_DEFENDER_ARMIES = 0x10d, ARMY_TABLE = 0x8880, ARMY_SIZE = 22, ARMY_HERO = 10, RECORD = 50,
       RECORD_STACK = 6, RECORD_STACK_SIZE = 8, RECORD_DEFENDER = 22, RECORD_ATTACKER = 24, RECORD_ARMIES = 26,
       RECORD_HEROES = 28, RECORD_NAME = 30, NEUTRAL = 15, WAR = 2, WAR_PLAN = 8, EVENT_WAR = 8,
       WAR_MESSAGE = 0x70, WAR_MESSAGE_WAIT = 0x14, TILE_ROW = 0xe0 };

/* 2.2.4 8360:222d. Attacking the owner of the square at ds:0x82b6/0x82b4 declares war on it: breaking peace costs
   100+1d100 and breaking a treaty 10+1d15 (side counter, update 0x1e), both directions of the relation become
   war (bits 0-1) with a war plan (bits 2-3) and both rows are sent (update 0x17). A remote attacker's view is
   refreshed and the city fight started; a local one in a diplomacy game is told. The event is recorded. */
void w2d_declareWarOnAttack(const uint8_t *target_y, const uint8_t *target_x, const uint8_t *tiles,
                            uint8_t *state, const uint8_t *strings, const uint8_t *text)
{
    int16_t y = d14_rd16(target_y, 0), x = d14_rd16(target_x, 0), side = d14_rd16(state, D14_SIDE);
    int16_t owner = tiles[(uint32_t)(y * TILE_ROW + 2 * x + 1)] & 15;
    uint8_t *out, *back;
    if (owner == NEUTRAL)
        return;
    out = state + D14_RELATIONS + 8u * (uint32_t)side + (uint32_t)owner;
    back = state + D14_RELATIONS + 8u * (uint32_t)owner + (uint32_t)side;
    if ((*out & 3) == 0)
        W2D_CALL(w2d_l14_dSideStatAdd)(side, (int16_t)(W2D_CALL(w2d_l14_dDice)(1, 100, 0) + 100));
    else if ((*out & 3) == 1)
        W2D_CALL(w2d_l14_dSideStatAdd)(side, (int16_t)(W2D_CALL(w2d_l14_dDice)(1, 15, 0) + 10));
    *out = (uint8_t)((*out & 0xfc) | WAR);
    *back = (uint8_t)((*back & 0xfc) | WAR);
    *out = (uint8_t)((*out & 0xf3) | WAR_PLAN);
    *back = (uint8_t)((*back & 0xf3) | WAR_PLAN);
    W2D_CALL(w2d_l14_dDiplomacyRow)(side);
    W2D_CALL(w2d_l14_dDiplomacyRow)(owner);
    if (!W2D_CALL(w2d_l14_dLocalSide)()) {
        W2D_CALL(w2d_l14_dRefresh)(0, 0, 0);
        W2D_CALL(w2d_l14_dCityCombat)(x, y);
    }
    if (W2D_CALL(w2d_l14_dLocalSide)() && d14_rd16(state, D14_DIPLOMACY_GAME)) {
        uint32_t line = W2D_CALL(w2d_l14_dString)(d14_rd16(strings, 0), WAR_MESSAGE, 2);
        W2D_CALL(w2d_l14_dFormat)(text, line, state + D14_SIDE_NAMES + D14_NAME_SIZE * (uint32_t)owner);
        W2D_CALL(w2d_l14_dMessage)(text, WAR_MESSAGE_WAIT, side);
    }
    W2D_CALL(w2d_l14_dEvent)(side, EVENT_WAR, side, owner, 0, 0);
}

/* The name sent with the record: the first defending hero's (its army's name slot), else the attacker's side. */
static const uint8_t *record_name(const uint8_t *battle, const uint8_t *armies, const uint8_t *state)
{
    int16_t count = (int8_t)battle[B_DEFENDER_COUNT];
    for (int16_t i = 0; i < count; ++i) {
        if (battle[B_DEFENDER_TYPES + i] == D14_HERO) {
            uint16_t at = (uint16_t)d14_rd16(battle, B_DEFENDER_ARMIES + 4u * (uint32_t)i);
            int16_t slot = (int8_t)armies[(uint32_t)(at - ARMY_TABLE) + ARMY_HERO];
            return state + D14_HERO_NAMES + D14_NAME_SIZE * slot;
        }
    }
    return state + D14_SIDE_NAMES + D14_NAME_SIZE * (uint32_t)battle[B_ATTACKER];
}

/* 2.2.4 8360:2436. Formats the 50-byte encounter record (sides, this player's number, both strengths, the
   defending stack's types, the counts of surviving armies and heroes, and a name) and sends it with
   update 0x59, formatted in the caller's 50-byte buffer (the original's stack frame). Sides outside 0..7 send
   nothing. The original writes past the eight stack words of its frame for a stack of more than eight; that is
   not modelled. */
void w2d_sendEncounterRecord(const uint8_t *battle, const uint8_t *armies, const uint8_t *state, uint8_t *record)
{
    int8_t attacker = (int8_t)battle[B_ATTACKER], defender = (int8_t)battle[B_DEFENDER];
    int16_t i, armies_left = 0, heroes_left = 0, count;
    const uint8_t *name;
    if (attacker < 0 || attacker >= 8 || defender < 0 || defender >= 8)
        return;
    record[0] = 1;
    record[3] = (uint8_t)attacker;
    record[4] = (uint8_t)defender;
    record[5] = (uint8_t)W2D_CALL(w2d_l14_dMyNumber)();
    d14_wr16(record, RECORD_DEFENDER, d14_rd16(battle, B_ATTACKER_POWER));
    d14_wr16(record, RECORD_ATTACKER, d14_rd16(battle, B_DEFENDER_POWER));
    record[1] = 0;
    record[2] = 0;
    count = (int8_t)battle[B_ATTACKER_COUNT];
    for (i = 0; i < count; ++i) {
        if (battle[B_ATTACKER_TYPES + i] == D14_HERO)
            record[2] = 1;
        if (battle[B_LOST + i])
            record[1] = 1;
        else if (battle[B_ATTACKER_TYPES + i] == D14_HERO)
            ++heroes_left;
        else
            ++armies_left;
    }
    d14_wr16(record, RECORD_ARMIES, armies_left);
    d14_wr16(record, RECORD_HEROES, heroes_left);
    count = (int8_t)battle[B_DEFENDER_COUNT];
    for (i = 0; i < count && i < RECORD_STACK_SIZE; ++i)
        d14_wr16(record, RECORD_STACK + 2u * (uint32_t)i, (int8_t)battle[B_DEFENDER_TYPES + i]);
    for (; i < RECORD_STACK_SIZE; ++i)
        d14_wr16(record, RECORD_STACK + 2u * (uint32_t)i, -1);
    name = record_name(battle, armies, state);
    for (i = 0; i < D14_NAME_SIZE; ++i) {
        record[RECORD_NAME + i] = name[i];
        if (!name[i])
            break;
    }
    W2D_CALL(w2d_l14_dChat)(record);
}

/* Proof adapter: the record is built in a scratch block, so the traced sender can read it, and the block is
   left as it was, as the original leaves its stack. */
void w2d_sendEncounterRecordBlocks(const uint8_t *battle, const uint8_t *armies, const uint8_t *state,
                                   uint8_t *scratch)
{
    uint8_t saved[RECORD];
    for (uint32_t i = 0; i < RECORD; ++i)
        saved[i] = scratch[i];
    w2d_sendEncounterRecord(battle, armies, state, scratch);
    for (uint32_t i = 0; i < RECORD; ++i)
        scratch[i] = saved[i];
}

/* 2.2.4 7d09:006a. Copies the twelve default class costs (ds:0x1222) to the live table (ds:0x123a). When the
   scenario's terrain information loads (b538:0000), each of the four optional terrains it lacks (b538:2085)
   makes its class impassable (cost 7: classes 4, 5, 6 and 8), and the information is released. */
void w2d_resetClassCosts(const uint8_t *defaults, uint8_t *costs)
{
    static const uint8_t lost_class[4] = {4, 5, 6, 8};
    for (uint32_t i = 0; i < 24; ++i)
        costs[i] = defaults[i];
    if (!W2D_CALL(w2d_l14_dTerrainLoad)())
        return;
    for (int16_t kind = 0; kind < 4; ++kind)
        if (!W2D_CALL(w2d_l14_dTerrainHas)(kind))
            d14_wr16(costs, 2u * lost_class[kind], 7);
    W2D_CALL(w2d_l14_dTerrainFree)();
}
