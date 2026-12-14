#ifndef WARLORDS2_DELUXE_FIRST_TURN_H
#define WARLORDS2_DELUXE_FIRST_TURN_H
#include "scenario_garrison.h"
#include "saved_city.h"

/* Exported for the block-form checks (pilot_db2.c). */
int choose_hero_ally_type(const struct W2DSavedPlayer *p, uint32_t *seed);
int w2d_chooseHeroArrival(const W2DArmyMap *map, const uint8_t *city, uint32_t *seed, W2DPoint *at);
void w2d_xInitDice(uint32_t *state, uint32_t clock_seconds);
int w2d_openScenarioSession(const W2DScenario *scenario, const W2DArmy *armies,
                            const W2DScenarioPosition *position, W2DSavedCitySession *session);
int w2d_offerInstalledStartingHero(W2DSavedCitySession *session, const char *install);
int w2d_laterHeroOfferPrice(const W2DSavedCitySession *session, uint32_t *seed, int *cities);
int w2d_recruitLaterComputerHero(W2DSavedCitySession *session, const char *install);
int w2d_prepareInstalledLaterHeroOffer(W2DSavedCitySession *session, const char *install, int price,
                                      int cities, uint32_t seed);
int w2d_answerLaterHero(W2DSavedCitySession *session, int accepted);
int w2d_endScenarioTurn(W2DSavedCitySession *session);
int w2d_beginComputerOpening(W2DSavedCitySession *session, const char *install);
int w2d_setOfferedHeroName(W2DSavedCitySession *session, const char *name);
void w2d_recordSideNews(uint8_t *state, int16_t side, int8_t priority, int16_t detail,
                        int16_t location, const char *name);
int w2d_answerStartingHero(W2DSavedCitySession *session, int accepted);
#endif
