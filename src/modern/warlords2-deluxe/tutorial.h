#ifndef WARLORDS2_DELUXE_TUTORIAL_H
#define WARLORDS2_DELUXE_TUTORIAL_H
#include "saved_player.h"

enum W2DTutorialPage {
    W2D_TUTORIAL_HERO, W2D_TUTORIAL_PRODUCTION, W2D_TUTORIAL_SELECT,
    W2D_TUTORIAL_MOVE, W2D_TUTORIAL_FIGHT, W2D_TUTORIAL_SEARCH,
    W2D_TUTORIAL_MORE_PRODUCTION, W2D_TUTORIAL_SECOND_TURN, W2D_TUTORIAL_WELCOME,
    W2D_TUTORIAL_END_TURN, W2D_TUTORIAL_CITY_VICTORY
};

void w2d_tutorialPage(W2DSavedCitySession *s, int page, uint8_t seen_bit);
void w2d_tutorialProduction(W2DSavedCitySession *s);
void w2d_tutorialArmyPosition(W2DSavedCitySession *s);
int w2d_writeTutorialPage(const char *install, int page, FILE *out);
#endif
