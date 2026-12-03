#ifndef WARLORDS2_DELUXE_COMPUTER_CITIES_H
#define WARLORDS2_DELUXE_COMPUTER_CITIES_H
#include "saved_player.h"

#define W2D_GARRISON_LIMIT 16

int16_t w2d_findNextStandingArmy(const W2DArmyMap *map, int16_t side, W2DPoint *cursor);
void w2d_markFlyerProduction(const W2DSavedCitySession *session, W2DComputerPlan *plan);
void w2d_rateComputerProduction(W2DSavedCitySession *session, int active_assault);
int16_t w2d_findNearbyNeutralCities(const W2DSavedCitySession *session, int16_t origin,
                                    uint8_t nearby[6], uint8_t distances[6]);
int w2d_cityApproachCost(const W2DMovementFrame *frame, W2DPoint at);
int w2d_redeployCityHeroes(W2DSavedCitySession *s);
int w2d_recoverIdleArmyGroups(W2DSavedCitySession *s);
int w2d_processStandingArmyOrders(W2DSavedCitySession *session);
int w2d_arrangeNewComputerGarrison(W2DSavedCitySession *session, int16_t city);
int w2d_evaluateComputerCities(W2DSavedCitySession *session);
#endif
