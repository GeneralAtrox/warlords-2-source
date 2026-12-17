#ifndef WARLORDS2_CLASSIC_PILOT_AA3_H
#define WARLORDS2_CLASSIC_PILOT_AA3_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Round 6, group aa3: block forms of older turn-model rebuilds (diplomacy flags, temple quests, assault
   plans). Globals are passed as pointers to blocks with the original byte layout; memory handles and original
   callees follow block_hooks.h. */

void w2c_flagPendingDiplomacyBlock(const uint8_t *side, uint8_t *diplomacy);
void w2c_diplomacyInitBlock(const uint8_t *enabled, uint8_t *diplomacy);
int16_t w2c_avoidHumanConflictBlock(int16_t opponent, const uint8_t *enabled, const uint8_t *ai,
                                    const uint8_t *levels, const uint8_t *side, const uint8_t *active,
                                    const uint8_t *diplomacy, const uint8_t *policy);

/* Callees without a block-form rebuild reached with the original's own arguments (run as the original in the
   checker). Names end in aa3 so they never clash with another group's hooks. */
W2C_CALLEE(int16_t, w2c_citySackValueBlocksaa3, (int16_t city));
W2C_CALLEE(int16_t, w2c_cityPillageValueBlocksaa3, (int16_t city));
W2C_CALLEE(void, w2c_cityApplyPillageBlocksaa3, (int16_t city));
W2C_CALLEE(void, w2c_cityApplySackBlocksaa3, (int16_t city));
W2C_CALLEE(int16_t, w2c_diceBlocksaa3, (int16_t count, int16_t faces, int16_t adjustment));
W2C_CALLEE(int16_t, w2c_sprintfBlocksaa3, (uint8_t *dest, const uint8_t *format, const uint8_t *name));
W2C_CALLEE(void, w2c_showMessageBlocksaa3, (const uint8_t *text));
W2C_CALLEE(void, w2c_makeCityRuinsBlocksaa3, (int16_t x, int16_t y, int16_t flag));
W2C_CALLEE(void, w2c_cityFocusBlocksaa3, (int16_t x, int16_t y));
W2C_CALLEE(int16_t, w2c_rescanLeaderAlternateBlocksaa3, (void));
W2C_CALLEE(int16_t, w2c_rescanRazedCity, (int16_t x, int16_t y));

W2C_CALLEE(int16_t, w2c_assaultCityBusyBlocksaa3, (int16_t city));
W2C_CALLEE(int16_t, w2c_mapDistanceBlocksaa3, (int16_t x1, int16_t y1, int16_t x2, int16_t y2));
W2C_CALLEE(void, w2c_cancelAssaultBlocksaa3, (int16_t group, int16_t flag));
W2C_CALLEE(void, w2c_cityGarrisonBlocksaa3, (int16_t city, int16_t flag));
W2C_CALLEE(void, w2c_assaultSupportBlocksaa3, (int16_t group));

W2C_CALLEE(int16_t, w2c_collectStackBlocksaa3, (int16_t x, int16_t y, uint8_t *list, int16_t modeA, int16_t modeB, int16_t minimum));
W2C_CALLEE(void, w2c_listStackBlocksaa3, (uint8_t *list, int16_t mode, int16_t city, int16_t flag));
W2C_CALLEE(int16_t, w2c_moveStackToBlocksaa3, (int16_t x, int16_t y, int16_t flag));

W2C_CALLEE(void, w2c_screenFocusBlocksaa3, (int16_t flag));
W2C_CALLEE(void, w2c_assaultAfterMarchBlocksaa3, (int16_t group));

W2C_CALLEE(void, w2c_revealQuestSiteBlocksaa3, (int16_t side, int16_t x, int16_t y));
W2C_CALLEE(void, w2c_updateSiteTilesBlocksaa3, (int16_t side));
W2C_CALLEE(void, w2c_questSiteNoticeBlocksaa3, (int16_t side));
W2C_CALLEE(void, w2c_createAllyArmyBlocksaa3, (int16_t type, int16_t x, int16_t y));
W2C_CALLEE(void, w2c_questHistoryBlocksaa3, (int16_t side, int16_t kind, int32_t value, const uint8_t *name));
W2C_CALLEE(void, w2c_heroExperienceBlocksaa3, (uint8_t *hero, int16_t amount));

/* 5db9:0656 (FUN_5db9_0656): copies city `city`'s six neighbour cities (and their route costs) out of the AI's
   neighbour table (far pointer ds:0x40ea); 1 when one of them equals `key`. */
int16_t w2c_cityNeighbourListBlock(int16_t city, uint16_t key, uint8_t *neighbours, uint8_t *costs,
                                   const uint8_t *table);

void w2c_computerPillageCityBlock(const uint8_t *policy, const uint8_t *razing, W2cRandom *r, int16_t city, const uint8_t *side, uint8_t *cities, uint8_t *income,
                                  uint8_t *sides, uint8_t *loot, const uint8_t *unitRecords);
void w2c_computerSackCityBlock(const uint8_t *policy, const uint8_t *razing, W2cRandom *r, int16_t city, const uint8_t *side, uint8_t *cities, uint8_t *income,
                               uint8_t *sides, uint8_t *loot, const uint8_t *unitRecords);
int16_t w2c_computerRazeCityBlock(const uint8_t *policy, const uint8_t *razing, W2cRandom *r, int16_t city, int16_t anyNeighbours, const uint8_t *side,
                                  uint8_t *cities, uint8_t *income, uint8_t *sides, uint8_t *loot, const uint8_t *table,
                                  const uint8_t *unitRecords, uint8_t *map);

int16_t w2c_replaceAssaultRallyBlock(int16_t group, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                                     const uint8_t *table);
int16_t w2c_revalidateAssaultBlock(int16_t group, const uint8_t *cities, uint8_t *ai, const uint8_t *table);
void w2c_adjustIsolatedRallyBlock(int16_t group, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                                  const uint8_t *table);
int16_t w2c_trackAssaultCaptureBlock(int16_t group, int16_t city, const uint8_t *cities, uint8_t *ai,
                                     const uint8_t *table);
void w2c_assaultSupportBlock(int16_t group, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                             const uint8_t *table, uint8_t **leader, uint8_t *list);
int16_t w2c_marchAssaultRosterBlock(int16_t group, int16_t *list, int16_t city, const uint8_t *side,
                                    uint8_t *cities, uint8_t *sides, uint8_t *income, uint8_t *msg,
                                    const uint8_t *text, uint8_t *ai, const uint8_t *table, const uint8_t *tiles,
                                    const uint8_t *classes, const uint8_t *armies, uint8_t **leader);
void w2c_giveQuestRewardBlock(int16_t edition, uint8_t *ally, int16_t type, int16_t amount, const uint8_t *side, uint8_t *sides,
                              const uint8_t *names, uint8_t *items, const uint8_t *quests, uint8_t *sites,
                              const uint8_t *flag159, const uint8_t *flag3254, const uint8_t *levels,
                              uint8_t *armies);
#endif
