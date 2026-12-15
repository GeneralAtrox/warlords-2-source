#ifndef WARLORDS2_CLASSIC_COMPUTER_H
#define WARLORDS2_CLASSIC_COMPUTER_H

#include "new_world.h"

enum { W2C_CARD_BYTES = 103 };
/* Each of the four original campaign plans occupies 92 bytes. */
typedef struct {
    int16_t active, opponent, target, donor[4];
    int16_t objectives[6], fields_1a[6], objective_cost[6], objective_priority[6];
    int16_t party_leader[4], staging_city[6], fields_52[3], minimum_move, flags;
} W2cAIPlan;

typedef struct {
    int16_t settings[43];
    uint8_t role[100], turns_held[100], flags[100], garrison[100], reserve[100];
    int16_t plan_count;
    W2cAIPlan plans[4];
    int16_t opponent[7][8];
} W2cAIPlayer;

typedef struct W2cComputer {
    W2cAIPlayer player[8];
    int16_t personality[8], side_policy[8], distribute_cities;
    uint8_t card[8][W2C_CARD_BYTES];
    W2cRandom *random;
    int8_t *unit_grades;
    const uint8_t *unit_records;
    uint8_t *city_defence;
    int16_t quest_active[8], quest_type[8], quest_target[8];
    W2cPoint last_army, encounter_target;
    int16_t encounter_result, encounter_army;
    struct W2cCombat *combat;
    int16_t quest_hero[8], quest_goal[8], quest_progress[8], quest_game_ended, quest_notice[8];
    int16_t quest_reward_type[8], quest_reward_value[8];
    int16_t quest_battle_hero;
    int16_t last_neutral_origin, last_neutral_target;
} W2cComputer;

typedef struct {
    int16_t index[6], city[6], site[6], flight_item[6];
} W2cAIHeroes;

int w2c_configureSetupSides(W2cTurn *turn, W2cCity *cities);
void w2c_applyComputerCard(W2cTurn *turn, int side, int difficulty);
void w2c_initComputerPlayer(W2cTurn *turn, int side);
void w2c_initComputerPlayers(W2cTurn *turn);
void w2c_prepareComputerCities(W2cTurn *turn);
void w2c_claimNearbyRegion(W2cTurn *turn);
void w2c_collectComputerHeroes(W2cTurn *turn, W2cAIHeroes *heroes);
void w2c_prepareComputerHeroes(W2cTurn *turn);
void w2c_runComputerRuinGoals(W2cTurn *turn, const W2cAIHeroes *heroes);
void w2c_scoutWithArmy(W2cTurn *turn, int index);
void w2c_scoutFromCity(W2cTurn *turn, int index, int city);
void w2c_resumeComputerScouts(W2cTurn *turn);
void w2c_markFlyingCities(W2cTurn *turn);
void w2c_checkCitySeen(W2cTurn *turn, int city);
void w2c_clearSeenCityFlags(W2cTurn *turn);
void w2c_updateHiddenCityPlans(W2cTurn *turn);
void w2c_evaluateComputerCities(W2cTurn *turn, int side);
int w2c_wantedGarrison(const W2cTurn *turn, int city);
void w2c_reviewAssaultSuppliers(W2cTurn *turn);
void w2c_prepareComputerAssaults(W2cTurn *turn);
void w2c_clearAssaultPlan(W2cTurn *turn, int index);
int w2c_revalidateAssault(W2cTurn *turn, int index);
int w2c_runAssaultParty(W2cTurn *turn, int index);
int w2c_pickAssaultOpponent(const W2cTurn *turn);
/* Route costs over the city links from one city (5f19:058a): reached flags and costs per city. */
typedef struct {
    uint8_t reached[100];
    int16_t cost[100];
} W2cAssaultRoutes;
int w2c_avoidHumanConflict(const W2cTurn *turn, int opponent);
void w2c_traceAssaultRoutes(const W2cTurn *turn, int origin, W2cAssaultRoutes *routes);
int w2c_selectAssaultObjectives(const W2cTurn *turn, int stronghold, int opponent, W2cAIPlan *plan,
                                W2cAssaultRoutes *routes);
int w2c_chooseAssaultRally(const W2cTurn *turn, int opponent, W2cAIPlan *plan);
void w2c_rollAssaultPolicy(W2cTurn *turn, int slot);
void w2c_releaseRallyDonors(W2cTurn *turn, int city);
void w2c_planAssaultMarch(W2cTurn *turn, int slot);
void w2c_createAssaultPlan(W2cTurn *turn);
int w2c_rankGarrison(W2cTurn *turn, int city, int count, int16_t *input, int16_t *sorted);
int w2c_positionCityGarrison(W2cTurn *turn, int city, int force);
void w2c_reviewGarrisons(W2cTurn *turn);
int w2c_visibleNearArmy(const W2cTurn *turn, W2cPoint point);
int w2c_nearestArmyDistance(const W2cTurn *turn, W2cPoint from, int owner);
int w2c_unreservedNeutral(const W2cTurn *turn, int city, const int8_t reservations[100]);
void w2c_setArmyOrderTarget(W2cTurn *turn, W2cSelectedArmy *army, int order, int target);
int w2c_issueSoloExpeditionOrder(W2cTurn *turn, int army, int city);
int w2c_issueSoloScoutOrder(W2cTurn *turn, int army);
W2cSelectedArmy *w2c_nextComputerArmy(W2cTurn *turn);
int w2c_selectArmyGroup(W2cTurn *turn, W2cSelectedArmy *leader);
int w2c_activateSelectedArmies(W2cTurn *turn, int mode);
int w2c_marchComputerStack(W2cTurn *turn, W2cPoint destination, int silent);
int w2c_mayAttackCity(const W2cTurn *turn, int city);
int w2c_retargetCapturedCity(W2cTurn *turn);
void w2c_marchComputerArmies(W2cTurn *turn);
void w2c_rescueStrandedArmies(W2cTurn *turn);
void w2c_quickCityAttacks(W2cTurn *turn);
void w2c_reviewStrandedArmies(W2cTurn *turn);
void w2c_dispatchNeutralExpeditions(W2cTurn *turn);
int w2c_neutralNeighbours(const W2cTurn *turn, int city, uint8_t neighbours[6], uint8_t costs[6]);
void w2c_reviewHiddenProduction(W2cTurn *turn);
int w2c_canSupplyPlan(const W2cTurn *turn, int city, int allow_assigned);
int w2c_armySlotForPlan(W2cTurn *turn, int city, int16_t *slot);
void w2c_selectPlanSuppliers(W2cTurn *turn, int plan);
void w2c_refreshPlanSuppliers(W2cTurn *turn);
int w2c_replacementProductionSlot(const W2cTurn *turn, int city);
void w2c_buyProductionType(W2cTurn *turn, int city, int slot, int row);
void w2c_buyFlyingProduction(W2cTurn *turn, int city);
void w2c_computerProduction(W2cTurn *turn);
void w2c_vectorPlanProduction(W2cTurn *turn);

/* Exported from the files split from computer_armies.c so the comparison twins call them. */
int w2c_assaultCityOwner(const W2cTurn *t, int city);
void w2c_cancelAssaultGroup(W2cTurn *t, int index);
void w2c_abandonOldestAssault(W2cTurn *t);
int w2c_assaultObjectiveSlot(const W2cAIPlan *plan, int city);
void w2c_adjustIsolatedRally(W2cTurn *t, int index);
int w2c_replaceAssaultRally(W2cTurn *t, int index);
int w2c_issueRosterOrder(W2cTurn *t, const int *roster, int count, int order, int target, uint16_t flags);
int w2c_issueCityOrder(W2cTurn *t, const int *roster, int count, int city, uint16_t flags);
int w2c_chooseAlternateCity(W2cTurn *t, int war, int16_t scan_distance);
int w2c_rerouteCityAssault(W2cTurn *t, int city, W2cPoint target);
void w2c_pruneAssaultLeaders(W2cTurn *t, int index);
void w2c_registerAssaultLeader(W2cTurn *t, int index, const int roster[8], int count);
void w2c_assaultSupport(W2cTurn *t, int index);
void w2c_trackAssaultCapture(W2cTurn *t, int index, int city);
int w2c_marchAssaultRoster(W2cTurn *t, int index, const int roster[8], int count, int city);
void w2c_gatherAssaultParties(W2cTurn *t, int index);
int w2c_attackFromRally(W2cTurn *t, int index);
void w2c_disbandComputerArmy(W2cTurn *t, int index);
int w2c_chooseRescueCity(W2cTurn *t, int party_size);
void w2c_sendStrandedArmyHome(W2cTurn *t, int index);
void w2c_tryQuickCityAttack(W2cTurn *t, int city);
void w2c_sendToPassiveNeutral(W2cTurn *t, int city, int army, int8_t reservations[100], int *scout_instead);

/* Exported from the files split from computer_ruins.c so the comparison twins call them. */
void w2c_sendRuinScout(W2cTurn *turn, int index, int city);
int w2c_scoutVisitSite(W2cTurn *turn, W2cSelectedArmy *army, W2cPoint nearby);

#endif
