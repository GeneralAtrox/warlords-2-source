#ifndef WARLORDS2_CLASSIC_PILOT_X3_H
#define WARLORDS2_CLASSIC_PILOT_X3_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_n.h"
#include "pilot_p.h"
#include "pilot_t.h"
#include "random.h"

/* Round 5, agent x3: block forms of the computer's assault-plan routines (5f19, 59bf:01b3). Globals are passed as
   pointers to blocks with the original byte layout; `ai` is the block the far pointer at ds:0x40ee points at (the
   computer's per-side record, assault plans of 0x5c bytes from +0x24c); memory handles and original callees follow
   block_hooks.h. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments (hooks in pilot_x3h.c). */
W2C_CALLEE(int16_t, w2c_pickAssaultStrongholdBlocks, (int16_t side));
W2C_CALLEE(void, w2c_costMapFromCityBlocks, (int16_t city, int16_t side));

W2C_CALLEE(int16_t, w2c_canSupplyPlanBlocks, (int16_t city, int16_t flag));
W2C_CALLEE(void, w2c_planAssaultMarchBlocks, (int16_t slot));

void w2c_clearAssaultPlanBlock(uint8_t *ai, int16_t index);
void w2c_releaseRallyDonorsBlock(const uint8_t *ai, uint8_t *cities, int16_t city);
void w2c_rollAssaultPolicyBlock(W2cRandom *r, int16_t index, const uint8_t *side, const uint8_t *personality,
                                 const uint8_t *levels, const uint8_t *sides, uint8_t *ai);
int16_t w2c_selectAssaultObjectivesBlock(int16_t rally, int16_t owner, uint8_t *objectives, uint8_t *costs,
                                         const uint8_t *cityCount, const uint8_t *cities, const uint8_t *ai,
                                         uint8_t *table);
int16_t w2c_chooseAssaultRallyBlock(W2cRandom *r, int16_t slot, int16_t opponent, uint8_t *objectives,
                                    uint8_t *costs, uint8_t **handle, uint8_t **table, const uint8_t *side,
                                    const uint8_t *cityCount, const uint8_t *cities, const uint8_t *ai,
                                    const uint8_t *links);
void w2c_reviewAssaultSuppliersBlock(const uint8_t *side, const uint8_t *cityCount, const uint8_t *cities,
                                     const uint8_t *traits, uint8_t *ai, const uint8_t *enhanced);
void w2c_createAssaultPlanBlock(W2cRandom *r, const uint8_t *side, const uint8_t *cityCount, const uint8_t *cities,
                                uint8_t *relations, const uint8_t *personality, const uint8_t *levels,
                                const uint8_t *sides, const uint8_t *traits, const uint8_t *links, uint8_t **handle,
                                uint8_t **table, uint8_t *ai, const uint8_t *enhanced);
#endif
