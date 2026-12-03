#ifndef WARLORDS2_DELUXE_COMPUTER_NEUTRAL_H
#define WARLORDS2_DELUXE_COMPUTER_NEUTRAL_H
#include "saved_player.h"

typedef struct {
    uint8_t en_route[100];
    int16_t origin, army, target;
    int16_t candidates[8];
    uint8_t candidate_count;
} W2DNeutralOrder;

int16_t w2d_nearestPlayerArmyDistance(const W2DSavedCitySession *session, W2DPoint from, int16_t owner);
W2DPoint w2d_nearestCityCorner(W2DPoint army, W2DPoint city);
int16_t w2d_findUnassignedNeutralCity(const W2DSavedCitySession *s, int16_t city, const uint8_t en_route[100]);
/* Returns 1 for an expedition, 2 when the phase needs no dispatch, or 0 on failure. */
int w2d_beginNeutralCityOrder(W2DSavedCitySession *s, W2DNeutralOrder *order);
int w2d_fightNeutralCity(W2DSavedCitySession *s, const W2DNeutralOrder *order);
int w2d_continueNeutralOrder(W2DSavedCitySession *s, W2DNeutralOrder *order);
int w2d_finishNeutralCityOrders(W2DSavedCitySession *s, const W2DNeutralOrder *order);
int w2d_cityProductionUnderway(const W2DCityRecord *city);
int w2d_sackComputerCity(W2DSavedCitySession *s, int16_t target);
int w2d_resolveComputerCityEncounter(W2DSavedCitySession *s, int target, W2DPoint goal);
int w2d_orderGarrisonAssault(W2DSavedCitySession *s, W2DArmy *const troops[8], int count, int target, int first_group);
int w2d_processComputerProduction(W2DSavedCitySession *session);
#endif
