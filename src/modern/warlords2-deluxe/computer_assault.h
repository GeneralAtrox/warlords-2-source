#ifndef WARLORDS2_DELUXE_COMPUTER_ASSAULT_H
#define WARLORDS2_DELUXE_COMPUTER_ASSAULT_H
#include "saved_player.h"

int w2d_considerNewAssault(W2DSavedCitySession *session);
int w2d_advanceExistingAssault(W2DSavedCitySession *session);
int w2d_refreshAssaultTargets(W2DSavedCitySession *session, uint8_t *formation);
void w2d_assignAssaultProduction(W2DSavedCitySession *session);
void w2d_restoreAssaultRally(W2DSavedCitySession *session);
/* Exported for the block-form checks (pilot_db2.c); not part of the game's interface. */
int rank_assault_rivals(W2DSavedCitySession *s);
int rank_assault_targets(const W2DSavedCitySession *s, int rival, int distance[100], uint8_t *record);
int roll_assault_policy(W2DSavedCitySession *s, const uint8_t *plan);
void cancel_assault_plan(W2DComputerPlan *plan, int slot, int city_count);
#endif
