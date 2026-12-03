#ifndef WARLORDS2_DELUXE_COMPUTER_ASSAULT_H
#define WARLORDS2_DELUXE_COMPUTER_ASSAULT_H
#include "saved_player.h"

int w2d_considerNewAssault(W2DSavedCitySession *session);
int w2d_advanceExistingAssault(W2DSavedCitySession *session);
int w2d_refreshAssaultTargets(W2DSavedCitySession *session, uint8_t *formation);
void w2d_assignAssaultProduction(W2DSavedCitySession *session);
void w2d_restoreAssaultRally(W2DSavedCitySession *session);
#endif
