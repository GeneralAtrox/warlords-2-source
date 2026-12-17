#include "dlane11b.h"
#include "strategy.h"
#include <string.h>

/* Deluxe 2.2.4 computer-plan routines. The original keeps one 1,068-byte record per side, each behind a far pointer
 * in the table at ds:0x7d0e (four bytes a side), and passes the record a routine works on through the far pointer
 * at ds:0xb22. The live functions take the eight records as one array: the adapters copy the records in and out. */

enum { L11B_PLAN = sizeof(W2DComputerPlan) };

static void l11b_plansIn(W2DComputerPlan plans[8], uint8_t *const blocks[8])
{
    for (int i = 0; i < 8; ++i)
        memcpy(plans[i].bytes, blocks[i], L11B_PLAN);
}

static void l11b_plansOut(uint8_t *const blocks[8], const W2DComputerPlan plans[8])
{
    for (int i = 0; i < 8; ++i)
        memcpy(blocks[i], plans[i].bytes, L11B_PLAN);
}

/* 6634:09ef: plan is the record behind ds:0xb22. */
void w2d_resetAssaultPlanSlotBlocks(uint8_t *plan, int16_t slot)
{
    w2d_resetAssaultPlanSlot((W2DComputerPlan *)plan, slot);
}

/* 654d:065d: p0..p7 are the records behind the table at ds:0x7d0e, state the game-state segment and seed the rand
 * state. The original resets sides 7 down to 0 through 7582:0919, handing each record over in ds:0xb22, which is
 * left at side 0's record (current, the cell of that far pointer). The record table is allocated (ds:0xb1c set). */
void w2d_resetComputerPlansBlocks(uint8_t **current, uint8_t *p0, uint8_t *p1, uint8_t *p2, uint8_t *p3, uint8_t *p4,
                                  uint8_t *p5, uint8_t *p6, uint8_t *p7, const uint8_t *state, uint32_t *seed)
{
    static W2DComputerPlan plans[8];
    uint8_t *const blocks[8] = {p0, p1, p2, p3, p4, p5, p6, p7};
    l11b_plansIn(plans, blocks);
    w2d_resetComputerPlans(plans, state, seed);
    l11b_plansOut(blocks, plans);
    *current = p0;
}

typedef struct {
    uint8_t *const *blocks;
    const W2DComputerPlan *plans;
} L11BNotify;

/* The record's table at +0x3bc goes out with 1762:1e8b, which reads it from the side's record itself. */
static void l11b_sendRecordTail(void *context, int16_t side, const uint8_t *table)
{
    const L11BNotify *n = (const L11BNotify *)context;
    (void)table;
    l11b_plansOut(n->blocks, n->plans);
    W2D_CALL(w2d_l11_bSendSetupRecordTail)(side);
}

/* 654d:0ab2 (x, y, defenders ds:0x8466, attackers ds:0x8446): the square's owner is the high byte's low nibble of the
 * map word at map + 0xe0 * y + 2 * x (segment 3dc1), its terrain the low byte, classed by the byte table at gs 0x710.
 * The defenders are the far pointers d[] (count ds:0x8445, signed), their alive flags ds:0x8384 + i; the attacker
 * leading the battle is a0 (ds:0x8446) and p0..p7 the side records. Only the fields the original reads are filled in. */
void w2d_recordStrategicBattleBlocks(int16_t x, int16_t y, const uint8_t *map, const uint8_t *gs, const uint8_t *count,
                                     const uint8_t *alive, uint8_t *a0, uint8_t *d0, uint8_t *d1, uint8_t *d2,
                                     uint8_t *d3, uint8_t *d4, uint8_t *d5, uint8_t *d6, uint8_t *d7, uint8_t *p0,
                                     uint8_t *p1, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6,
                                     uint8_t *p7)
{
    uint8_t *const d[8] = {d0, d1, d2, d3, d4, d5, d6, d7};
    uint8_t *const p[8] = {p0, p1, p2, p3, p4, p5, p6, p7};
    static W2DComputerPlan plans[8];
    static W2DBattle battle;
    static W2DFieldRoster roster;
    L11BNotify notify;
    const uint8_t *square = map + (uint16_t)(0xe0 * y + 2 * x);
    memset(&battle, 0, sizeof(battle));
    memset(&roster, 0, sizeof(roster));
    battle.defender_side = square[1] & 15;
    battle.defenders.count = (int8_t)count[0];
    for (int i = 0; i < 8; ++i) {
        battle.defenders.alive[i] = (int8_t)alive[i];
        roster.defenders[i] = (W2DArmy *)d[i];
    }
    roster.attackers[0] = (W2DArmy *)a0;
    roster.tile_class = gs[0x710 + square[0]];
    notify.blocks = p;
    notify.plans = plans;
    l11b_plansIn(plans, p);
    w2d_recordStrategicBattle(plans, &battle, &roster, l11b_sendRecordTail, &notify);
    l11b_plansOut(p, plans);
}
