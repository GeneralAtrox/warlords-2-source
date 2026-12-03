#ifndef WARLORDS2_DELUXE_STRATEGY_H
#define WARLORDS2_DELUXE_STRATEGY_H
#include "combat.h"

/* Persistent strategic records have the same 1,068-byte layout in each DOS release. */
typedef struct { uint8_t bytes[1068]; } W2DComputerPlan;

void w2d_setComputerDifficulty(W2DComputerPlan *plan, int level, uint32_t *seed);
void w2d_resetComputerPlan(W2DComputerPlan *plan, const uint8_t *state, int side, uint32_t *seed);
void w2d_resetComputerPlans(W2DComputerPlan plans[8], const uint8_t *state, uint32_t *seed);
void w2d_resetAssaultPlanSlot(W2DComputerPlan *plan, int slot);
void w2d_recordStrategicBattle(W2DComputerPlan plans[8], const W2DBattle *battle,
                               const W2DFieldRoster *roster,
                               void (*notify)(void *, int16_t, const uint8_t *), void *context);
#endif
