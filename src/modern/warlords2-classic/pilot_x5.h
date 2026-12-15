#ifndef WARLORDS2_CLASSIC_PILOT_X5_H
#define WARLORDS2_CLASSIC_PILOT_X5_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_a.h"
#include "pilot_r.h"

/* Round 5, agent x, group x5. Globals are passed as pointers to blocks with the original byte layout. A global
   that holds a far pointer is passed as its cell (uint8_t **): a pointer variable that points at the record. */

/* 623c:0c7e: sets the destination of an army record for an order of a given kind. */
void w2c_setArmyOrderTargetBlock(uint8_t *army, int16_t order, int16_t target, const uint8_t *side,
                                 const uint8_t *cities, const uint8_t *items, const uint8_t *sites);
/* 623c:15c5: percent of simulated attacks on (x, y) that leave the result word at +2 zero. */
int16_t w2c_estimateComputerCityAttackBlock(int16_t x, int16_t y, const uint8_t *ai, uint8_t *lastResult,
                                            const uint8_t *result);
/* 89e0:17e7: orders the group panel rows by rank then grade and marks the first row group. panel is the block at
   ds:0x6830, far pointers inside it (and in state, ds:0x5dfe, 0x68 bytes) are offset and segment words naming
   a record of the army block (0x8880 + 22i). */
void w2c_arrangeGroupPortraitsBlock(int16_t sort, const uint8_t *count, const uint8_t *side,
                                    const uint8_t *types, uint8_t *panel, const uint8_t *armies);
/* 8c07:05c4: nearest unvisited army of the current side; returns its offset in the army block (0x8880 + 22i)
   or 0 when none. */
uint16_t w2c_nextComputerArmyBlock(const uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                   uint8_t *selection);
/* 8c07:0955: marks the selected armies and keeps the selected hero. */
int16_t w2c_activateSelectedArmiesBlock(int16_t mode, uint8_t *activeMode, uint8_t *state, uint8_t *armies);
/* 623c:0ae7: gives the armies of party an order; returns 0 for an empty party, else 1. state is the block at ds:0x5dfe. */
int16_t w2c_issueRosterOrderBlock(const int16_t *party, int16_t kind, int16_t index, int16_t flags,
                                  const uint8_t *side, const uint8_t *types, uint8_t *armies,
                                  const uint8_t *cities, const uint8_t *items, const uint8_t *sites,
                                  uint8_t *state, const uint8_t *armyCount, const uint8_t *levels,
                                  const uint8_t *units, uint8_t *modes, uint8_t *multiple, uint8_t *preview);
/* 89e0:0d30: fills the group panel from the armies on the current army's tile. */
void w2c_openGroupPanelBlock(const uint8_t *twoMarked, uint8_t *state, uint8_t *panel, uint8_t *panelCount,
                             const uint8_t *side, const uint8_t *types, uint8_t *armies);
/* 5ad0:15c3: a hero has marched to a site; runs the site search and the follow-up marches. Returns 0 or 2. */
int16_t w2c_visitRuinAfterMarchBlock(int16_t hero, int16_t site, const uint8_t *sites, uint8_t *armies,
                                     const uint8_t *map, const uint8_t *cls, uint8_t *state,
                                     const uint8_t *side, const uint8_t *armyCount, const uint8_t *flag11e,
                                     const uint8_t *flag124, const uint8_t *table1103,
                                     const uint8_t *table45c8);
/* 5ad0:05ff: reassesses the selected stack's city order; returns 0 or 1. state is the block at ds:0x5dfe, scratch
   12 bytes the original keeps on its stack (cleared again before returning). */
int16_t w2c_retargetCapturedCityBlock(const uint8_t *cities, const uint8_t *items, const uint8_t *sites,
                                      const uint8_t *side, const uint8_t *ai, const uint8_t *flag11a,
                                      const uint8_t *flag124, const uint8_t *armyCount, uint8_t *armies,
                                      uint8_t *state, uint8_t *lastResult, const uint8_t *result,
                                      uint8_t *scratch);
/* 5ad0:0000: the computer's march controller; returns 1. */
int16_t w2c_marchComputerArmiesBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                     uint8_t *state, const uint8_t *cityCount, const uint8_t *cities,
                                     const uint8_t *items, const uint8_t *sites, const uint8_t *ai,
                                     const uint8_t *map, const uint8_t *cls, uint8_t *selection,
                                     const uint8_t *flag11a, const uint8_t *flag124, uint8_t *lastResult,
                                     const uint8_t *result, uint8_t *scratch);
#endif
