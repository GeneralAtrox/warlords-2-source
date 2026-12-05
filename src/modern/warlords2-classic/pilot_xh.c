#include "pilot_xh.h"
#include "pilot_x3.h"

/* Original-callee hooks of round 5 agent x (see block_hooks.h). */
W2C_CALLEE_HOOK(void, w2c_clearAssaultPlanBlocks, (int16_t index))
W2C_CALLEE_HOOK(int16_t, w2c_revalidateAssaultBlocks, (int16_t group))
W2C_CALLEE_HOOK(void, w2c_adjustIsolatedRallyBlocks, (int16_t group))
W2C_CALLEE_HOOK(int16_t, w2c_replaceAssaultRallyBlocks, (int16_t group))
W2C_CALLEE_HOOK(void, w2c_assaultSupportBlocks, (int16_t group))
W2C_CALLEE_HOOK(void, w2c_positionCityGarrisonBlocks, (int16_t city, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_stackMovementModeBlocks, (void))
W2C_CALLEE_HOOK(int16_t, w2c_marchAssaultRosterBlocks, (int16_t group, int16_t *list, int16_t city))
W2C_CALLEE_HOOK(int16_t, w2c_estimateCityAttackBlocks, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(int16_t, w2c_cityApproachCostBlocks, (int16_t city, int16_t *outX, int16_t *outY, uint8_t *path,
                                                    int16_t flag))
W2C_CALLEE_HOOK(void, w2c_reviewAssaultSuppliersBlocks, (void))

W2C_CALLEE_HOOK(int16_t, w2c_pickAssaultStrongholdBlocks, (int16_t side))
W2C_CALLEE_HOOK(void, w2c_costMapFromCityBlocks, (int16_t city, int16_t side))
W2C_CALLEE_HOOK(int16_t, w2c_canSupplyPlanBlocks, (int16_t city, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_planAssaultMarchBlocks, (int16_t slot))

W2C_CALLEE_HOOK(int16_t, w2c_cityGarrisonCheckBlocks, (int16_t city, int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_attackedPercentBlocks, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_advanceUnitStepBlocks, (int16_t army, int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_cityAttackAllowedBlocks, (int16_t city))
W2C_CALLEE_HOOK(void, w2c_cityNoticeBlocks, (int16_t city))
W2C_CALLEE_HOOK(void, w2c_siteSearchBlocks, (void))
W2C_CALLEE_HOOK(void, w2c_markStackArmyPointersBlocks, (int16_t *party))

W2C_CALLEE_HOOK(int16_t, w2c_freeGroupNumberBlocks, (void))
W2C_CALLEE_HOOK(int16_t, w2c_armiesAtTileBlocksx5, (int16_t x, int16_t y, int16_t *count))
W2C_CALLEE_HOOK(void, w2c_questAssignBlocks, (int16_t arg))
W2C_CALLEE_HOOK(void, w2c_marchArmyToTargetBlocks, (int16_t army, int16_t arg))
W2C_CALLEE_HOOK(int16_t, w2c_neutralNeighboursBlocksx5, (int16_t city, uint8_t *list, uint8_t *extra))

