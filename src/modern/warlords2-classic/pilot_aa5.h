#ifndef WARLORDS2_CLASSIC_PILOT_AA5_H
#define WARLORDS2_CLASSIC_PILOT_AA5_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_h.h"
#include "pilot_l.h"
#include "pilot_p.h"
#include "pilot_q.h"
#include "pilot_r.h"
#include "pilot_t.h"
#include "pilot_v.h"
#include "random.h"

/* Round 6, agent aa, group 5: block forms of the computer's quick city attacks, assault planning and hero
   goals (segments 5e97, 5f19, 6087). Globals are passed as pointers to blocks with the original byte layout:
   city records 0x41 bytes from 3c04:0x157d (count word at 0x157b), armies 0x16 bytes from 2e1d:0x8880 inside the
   map block 2e1d:0, the AI block the far pointer ds:0x40ee points at, the neighbour table ds:0x40ea points at
   (six ids per city, costs 600 bytes on). Original callees follow block_hooks.h. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments. */
W2C_CALLEE(int16_t, w2c_citySackValueBlocksaa5, (int16_t city));
W2C_CALLEE(void, w2c_beingSackedBlocksaa5, (int16_t city));
W2C_CALLEE(uint8_t, w2c_estimateCityAttackBlocksaa5, (int16_t x, int16_t y));

W2C_CALLEE(int16_t, w2c_nearestArmyDistanceBlocksaa5, (int16_t x, int16_t y, int16_t flag));
W2C_CALLEE(void, w2c_stackMovementModeBlocksaa5, (void));

static inline uint16_t aa5Word(const uint8_t *p, uint16_t at)
{
    return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8);
}

static inline void aa5Put(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

/* A city record: its byte offset in the block with the count word (x at +0, y at +2 of the record). */
#define AA5_CITY(i) ((uint16_t)(2 + (uint16_t)((i) * 0x41)))
/* Site records (31 bytes from 3c04:0x811, count word at 0x80f) and army records (22 bytes from 2e1d:0x8880, inside
   the map block that starts at 2e1d:0). */
#define AA5_SITE(i) ((uint16_t)(2 + (uint16_t)((i) * 0x1f)))
#define AA5_ARMY(map, i) ((map) + (uint16_t)(0x8880 + (uint16_t)((i) * 0x16)))
#define AA5_OWNER(cities, i) ((int16_t)(int8_t)(cities)[(uint16_t)(AA5_CITY(i) + 0x15)])

/* 1.02 5db9:0656 (FUN_5db9_0656) as the native lookup it is: the six neighbour ids of `city` (0xff none) and
   their costs from the table the pointer at ds:0x40ea points at. */
static inline void aa5Neighbours(const uint8_t *nbr, int16_t city, uint8_t ids[6], uint8_t costs[6])
{
    for (int k = 0; k < 6; ++k) {
        ids[k] = nbr[(uint16_t)(city * 6 + k)];
        costs[k] = nbr[(uint16_t)(city * 6 + k + 600)];
    }
}

/* 1.02 828e:044a (city_at): the first city whose x is the given x or x - 1 and y the given y or y - 1, or -1. */
static inline int16_t aa5CityAt(const uint8_t *cities, int16_t x, int16_t y)
{
    for (int16_t i = 0; i < (int16_t)aa5Word(cities, 0); ++i) {
        int16_t cx = (int16_t)aa5Word(cities, AA5_CITY(i)), cy = (int16_t)aa5Word(cities, (uint16_t)(AA5_CITY(i) + 2));
        if ((cx == x || cx == (int16_t)(x - 1)) && (cy == y || cy == (int16_t)(y - 1)))
            return i;
    }
    return -1;
}

int16_t w2c_computerConquestBlock(int16_t city, int16_t previousOwner, const uint8_t *side,
                                  const uint8_t *sideTypes, const uint8_t *turn, const uint8_t *ai);
void w2c_tryQuickCityAttackBlock(int16_t city, uint8_t *scratch, const uint8_t *side, const uint8_t *sides,
                                 const uint8_t *totals, const uint8_t *cities, const uint8_t *classes,
                                 const uint8_t *relations, const uint8_t *ai, uint8_t *map,
                                 const uint8_t *armyCount, uint8_t *state, uint8_t *twoMarked, const uint8_t *nbr);
void w2c_quickCityAttacksBlock(uint8_t *scratch, const uint8_t *side, const uint8_t *sides, const uint8_t *totals,
                               const uint8_t *cities, const uint8_t *classes, const uint8_t *relations,
                               const uint8_t *ai, uint8_t *map, const uint8_t *armyCount, uint8_t *state,
                               uint8_t *twoMarked, const uint8_t *nbr, const uint8_t *statuses);
int16_t w2c_findEnemyStrongholdBlock(W2cRandom *r, int16_t opponent, const uint8_t *cities, const uint8_t *nbr);
void w2c_traceAssaultRoutesBlock(int16_t origin, const uint8_t *cityCount, uint8_t *routes, const uint8_t *nbr);
void w2c_planAssaultMarchBlock(int16_t slot, uint8_t *ai, const uint8_t *cities, const uint8_t *nbr);
int16_t w2c_pickAssaultOpponentBlock_0e04(W2cRandom *r, const uint8_t *side, const uint8_t *sideTypes,
                                          const uint8_t *personality, const uint8_t *flag116,
                                          const uint8_t *flag128, const uint8_t *present, const uint8_t *sides,
                                          const uint8_t *dipScore, const uint8_t *relations,
                                          const uint8_t *cities, const uint8_t *ai, const uint8_t *nbr,
                                          const uint8_t *turn);
int16_t w2c_computerCanSearchSiteBlock(int16_t site, int16_t army, const uint8_t *sites, const uint8_t *map,
                                       const uint8_t *classes, const uint8_t *turn, const uint8_t *vis);
int16_t w2c_chooseComputerHeroGoalBlock(W2cRandom *r, int16_t slot, const uint8_t *targets, const uint8_t *ai);
void w2c_findComputerRuinBlock(int16_t slot, uint8_t *targets, const uint8_t *side, const uint8_t *flag11e,
                               const uint8_t *quests, const uint8_t *sites, const uint8_t *map,
                               const uint8_t *classes, const uint8_t *turn, const uint8_t *ranks, char *text,
                               const uint8_t *vis);
void w2c_findHeroEnemyCityBlock(int16_t slot, uint8_t *targets, const uint8_t *side, const uint8_t *cities,
                                const uint8_t *classes, const uint8_t *relations, const uint8_t *ai, uint8_t *map,
                                const uint8_t *armyCount, uint8_t *state, uint8_t *twoMarked);
int16_t w2c_issueComputerRuinOrderBlock(int16_t slot, int16_t kind, const uint8_t *targets, uint8_t *scratch,
                                        const uint8_t *sites, const uint8_t *items, uint8_t *map,
                                        const uint8_t *traits, const uint8_t *ai, const uint8_t *armyCount,
                                        const uint8_t *side, uint8_t *state, uint8_t *twoMarked);
#endif
