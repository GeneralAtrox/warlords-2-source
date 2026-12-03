#ifndef WARLORDS2_DELUXE_COMPUTER_HERO_H
#define WARLORDS2_DELUXE_COMPUTER_HERO_H
#include "saved_city.h"

typedef struct {
    int16_t army[6], city[6], ruin[6], flight[6];
    int16_t quest, quest_distance, site, site_distance;
    int16_t enemy_city, enemy_distance, item, item_distance;
} W2DComputerHeroes;

void w2d_collectComputerHeroes(W2DSavedCitySession *s, W2DComputerPlan *plan, W2DComputerHeroes *heroes);
int16_t w2d_claimUnassignedCityRegion(W2DSavedCitySession *s, int16_t home);
void w2d_updateComputerCityPostures(W2DSavedCitySession *s, W2DComputerPlan *plan);
void w2d_collectDroppedHeroItems(W2DSavedCitySession *s, int16_t hero, W2DPoint point);
int w2d_isNearVisibleTile(const uint8_t *roads, int16_t x, int16_t y);
int w2d_isComputerHeroSiteEligible(W2DSavedCitySession *s, int16_t site, int16_t hero);
int w2d_isComputerHeroItemEligible(W2DSavedCitySession *s, int16_t item);
int16_t w2d_chooseComputerHeroObjective(W2DComputerHeroes *targets, int slot, int garrison, uint32_t *seed);
void w2d_finishComputerArmyOrder(W2DArmyMap *map);
int w2d_finishComputerSiteArrival(W2DSavedCitySession *s);
int w2d_orderComputerHeroToSite(W2DSavedCitySession *s);
int w2d_prepareComputerHeroOrder(W2DSavedCitySession *s);
#endif
