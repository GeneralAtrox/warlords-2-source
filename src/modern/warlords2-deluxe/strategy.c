#include "strategy.h"
#include "saved_player.h"
#include <string.h>

static void set_word(uint8_t *p, int value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

void w2d_setComputerDifficulty(W2DComputerPlan *plan, int level, uint32_t *seed)
{
    static const uint8_t weights[3][9] = {
        {0,0,0,0,0,0,0,0,0}, {5,10,20,1,5,0,0,0,0}, {5,10,20,5,50,0,0,0,50}
    };
    uint8_t *p = plan->bytes;
    if (level < 0 || level > 2) return;
    set_word(p+10,30-10*level);
    set_word(p+0x48,level == 0);
    set_word(p+0x18,w2d_xDice(seed,1,level == 2 ? 10 : 4,0));
    set_word(p+(level == 2 ? 0x1a : 0x1e),w2d_xDice(seed,1,level == 2 ? 8 : 4,0));
    set_word(p+(level == 0 ? 0x1a : 0x1c),w2d_xDice(seed,1,level == 2 ? 6 : level == 1 ? 8 : 4,0));
    if (level) p[0xc] |= 1;
    set_word(p+0x24a,1 << level);
    set_word(p+0x38,level == 2);
    set_word(p+0x10,-1);
    set_word(p+0x12,-1);
    for (int i=0; i<9; ++i) set_word(p+0x26+2*i,weights[level][i]);
    set_word(p+0x42,level == 2);
    set_word(p+0x44,level ? 35 : 80);
}

void w2d_resetComputerPlan(W2DComputerPlan *plan, const uint8_t *state, int side, uint32_t *seed)
{
    uint8_t *p = plan->bytes;
    set_word(p+0x4a,0);
    set_word(p,0);
    set_word(p+0x20,10);
    memset(p+0x22,0,4);
    set_word(p+0xc,0);
    memset(p+0x16,0,10);
    set_word(p+0x4c,0);
    memset(p+0x26,0,18);
    int count=w2d_savedWord(state+0x157b);
    for (int i=count; i-- > 0;) {
        p[0x56+i]=w2d_savedWord(state+0x128) ? 4 : 0;
        p[0xba+i]=0;
        p[0x11e+i]=w2d_savedWord(state+0x124) ? 1 : 0;
    }
    int mode=w2d_savedWord(state+0xc0+2*side);
    int level=!w2d_savedWord(state+0xd0+2*side) || (mode != 0 && mode != 1) ? 2 : mode;
    w2d_setComputerDifficulty(plan,level,seed);
    for (int i=0; i<4; ++i) set_word(p+0x24c+0x5c*i,0);
    memset(p+0x3bc,0,112);
}

void w2d_resetComputerPlans(W2DComputerPlan plans[8], const uint8_t *state, uint32_t *seed)
{
    for (int i=8; i-- > 0;) w2d_resetComputerPlan(&plans[i],state,i,seed);
}

void w2d_resetAssaultPlanSlot(W2DComputerPlan *plan, int slot)
{
    uint8_t *record=plan->bytes+0x24c+0x5c*slot;
    set_word(record,0);
    memset(record+2,255,24);
    memset(record+0x26,255,44);
    memset(record+0x58,0,4);
}

void w2d_recordStrategicBattle(W2DComputerPlan plans[8], const W2DBattle *battle,
                               const W2DFieldRoster *r,
                               void (*notify)(void *, int16_t, const uint8_t *), void *context)
{
    if (battle->defender_side == 15) return;
    int losses=0, heroes=0;
    for (int i=0; i<battle->defenders.count; ++i) {
        if (!battle->defenders.alive[i]) {
            ++losses;
            heroes += r->defenders[i]->type == 28;
        }
    }
    uint8_t *p=plans[battle->defender_side].bytes + 2*r->attackers[0]->owner;
    int wiped=losses == battle->defenders.count;
    set_word(p+0x3bc,(uint16_t)w2d_savedWord(p+0x3bc)+heroes);
    set_word(p+0x3cc,(uint16_t)w2d_savedWord(p+0x3cc)+losses);
    set_word(p+0x3dc,(uint16_t)w2d_savedWord(p+0x3dc)+1);
    set_word(p+0x3ec,(uint16_t)w2d_savedWord(p+0x3ec)+wiped);
    if (r->tile_class == 10) {
        set_word(p+0x3fc,(uint16_t)w2d_savedWord(p+0x3fc)+1);
        set_word(p+0x40c,(uint16_t)w2d_savedWord(p+0x40c)+wiped);
    }
    if (notify) notify(context,battle->defender_side,plans[battle->defender_side].bytes+0x3bc);
}
