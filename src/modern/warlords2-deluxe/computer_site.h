#ifndef WARLORDS2_DELUXE_COMPUTER_SITE_H
#define WARLORDS2_DELUXE_COMPUTER_SITE_H
#include "saved_city.h"

int w2d_checkAlliedSite(W2DSavedCitySession *s, int16_t hero, int16_t site, uint32_t *seed);
void w2d_rewardAlliedSite(W2DSavedCitySession *s, int16_t hero, int16_t site, int allies, uint32_t seed);
void w2d_prepareOccupiedSiteSearch(W2DSavedCitySession *s, int16_t hero_id, int16_t site);
void w2d_searchAlliedSite(W2DSavedCitySession *s, int16_t hero, int16_t site, int allies, uint32_t seed);
int w2d_searchGoldSite(W2DSavedCitySession *s, int16_t hero, int16_t site);
int w2d_consultComputerSage(W2DSavedCitySession *s, int16_t hero, int16_t site);
int w2d_searchItemSite(W2DSavedCitySession *s, int16_t hero, int16_t site);
void w2d_blessArmiesAtTemple(W2DSavedCitySession *s, int16_t site);
void w2d_bindArmyMissionScratch(W2DSavedCitySession *s, int (*slot_one)(void *context), void *context);
int w2d_nextArmyMissionGroup(const W2DSavedCitySession *s, int first_group);
int w2d_assignHeroSiteMission(W2DSavedCitySession *s, W2DArmy *hero, int site, int in_city, int first_group);
void w2d_assignHeroItemMission(W2DSavedCitySession *s, W2DArmy *hero, int item, int in_city,
                               int first_group, W2DPoint destination);

#endif
