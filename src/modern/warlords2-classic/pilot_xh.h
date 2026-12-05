#ifndef WARLORDS2_CLASSIC_PILOT_XH_H
#define WARLORDS2_CLASSIC_PILOT_XH_H
#include <stdint.h>

#include "block_hooks.h"

/* Round 5, agent x: original callees of the computer's assault, scouting and group routines that have no
   block-form rebuild yet. They are reached with the original's own arguments; each hook is defined once, in
   pilot_xh.c. `ai` in the comments is the block the far pointer at ds:0x40ee points at. */

/* 1.02 5f19:08ba: clears one 0x5c-byte assault plan record of the AI block. */
W2C_CALLEE(void, w2c_clearAssaultPlanBlocks, (int16_t index));
/* 1.02 563e:041c: revalidates a group's target cities; returns how many it keeps. */
W2C_CALLEE(int16_t, w2c_revalidateAssaultBlocks, (int16_t group));
/* 1.02 563e:1579 (adjust_isolated_rally): refills a group's target list from the neighbours of its single target. */
W2C_CALLEE(void, w2c_adjustIsolatedRallyBlocks, (int16_t group));
/* 1.02 563e:02ed (replace_assault_rally): moves a group to the nearest free city of the current side; clears the group when none. */
W2C_CALLEE(int16_t, w2c_replaceAssaultRallyBlocks, (int16_t group));
/* 1.02 563e:16fd (assault_support): sends stacks against weak cities beside a group's supply cities. */
W2C_CALLEE(void, w2c_assaultSupportBlocks, (int16_t group));
/* 1.02 5ca7:023f (position_city_garrison): positions a city's garrison. */
W2C_CALLEE(void, w2c_positionCityGarrisonBlocks, (int16_t city, int16_t flag));
/* 1.02 1c8c:0529 (stack_movement_mode). */
W2C_CALLEE(void, w2c_stackMovementModeBlocks, (void));
/* 1.02 563e:0f1b (march_assault_roster): retargets a group's cities and drops army entries of the list not owned by the current side;
   list is the caller's 8-word stack buffer. Returns a flag. */
W2C_CALLEE(int16_t, w2c_marchAssaultRosterBlocks, (int16_t group, int16_t *list, int16_t city));
/* 1.02 623c:15c5 (estimate_computer_city_attack): percentage (0..100) of the side's stack tries that find the tile attacked. */
W2C_CALLEE(int16_t, w2c_estimateCityAttackBlocks, (int16_t x, int16_t y));
/* 1.02 59bf:0a85 (city_approach_cost): least path cost from a city over the path buffer `path`; the best step goes to outX, outY. */
W2C_CALLEE(int16_t, w2c_cityApproachCostBlocks, (int16_t city, int16_t *outX, int16_t *outY, uint8_t *path,
                                              int16_t flag));
/* 1.02 59bf:01b3 (review_assault_suppliers): reviews the supply cities of the computer's assault groups. */
W2C_CALLEE(void, w2c_reviewAssaultSuppliersBlocks, (void));
/* 1.02 5ca7:023f (ai_city_garrison_check): examines city `city`; the second argument is 1 here. */
W2C_CALLEE(int16_t, w2c_cityGarrisonCheckBlocks, (int16_t city, int16_t flag));
/* 1.02 623c:15c5: percentage (0..100) of the army-in-range probe (auto_ui_being_attacked) that finds nobody at
   map point (x, y). */
W2C_CALLEE(int16_t, w2c_attackedPercentBlocks, (int16_t x, int16_t y));
/* 1.02 57ea:0f46: one step of the computer's order for army `army`; `flag` is the city it was mustered from. */
W2C_CALLEE(void, w2c_advanceUnitStepBlocks, (int16_t army, int16_t flag));
/* 1.02 558d:0851: whether the current side may go for city `city` given its relations (1 yes, 0 no). */
W2C_CALLEE(int16_t, w2c_cityAttackAllowedBlocks, (int16_t city));
/* 1.02 59bf:0b95 (ai_city_seen_check): clears bit 0 of the AI's byte +0x11e for city `city` when the map around it
   holds a tile with flag 0x20. */
W2C_CALLEE(void, w2c_cityNoticeBlocks, (int16_t city));
/* 1.02 623c:14d3: records the armies of `party` in the stack-marking block at ds:0x5dfe, which ends in the far
   pointer ds:0x5e62 (the leader), so a function that also reads the leader runs it as the original. */
W2C_CALLEE(void, w2c_markStackArmyPointersBlocks, (int16_t *party));
/* 1.02 6536:0000 (site_search): the search of the site under the selected army. */
W2C_CALLEE(void, w2c_siteSearchBlocks, (void));
/* Round 5, agent x, group x5: callees without a block-form rebuild yet, reached with the original's own
   arguments (hooks defined in pilot_x5h.c). */
W2C_CALLEE(int16_t, w2c_freeGroupNumberBlocks, (void));
W2C_CALLEE(int16_t, w2c_armiesAtTileBlocksx5, (int16_t x, int16_t y, int16_t *count));
W2C_CALLEE(void, w2c_questAssignBlocks, (int16_t arg));
W2C_CALLEE(void, w2c_marchArmyToTargetBlocks, (int16_t army, int16_t arg));
W2C_CALLEE(int16_t, w2c_neutralNeighboursBlocksx5, (int16_t city, uint8_t *list, uint8_t *extra));
#endif
