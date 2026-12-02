#ifndef WARLORDS2_CLASSIC_RECRUITMENT_H
#define WARLORDS2_CLASSIC_RECRUITMENT_H

#include "production.h"

typedef struct W2cRecruit {
    uint8_t kind, unit, source, destination; /* 0 arrival, 1 dispatched, 2 raised locally */
    W2cSelectedArmy *army;
} W2cRecruit;

int16_t w2c_standardPlantedAt(const W2cTurn *turn, int16_t side, W2cPoint *tile);
void w2c_stopMissingStandardVectors(W2cTurn *turn);
int16_t w2c_cityFreeTile(W2cTurn *turn, int16_t city, int16_t nearby, W2cPoint *tile);
int16_t w2c_armyCanArrive(const W2cTurn *turn, int16_t unit, W2cPoint tile);
void w2c_releaseArmy(W2cSelectedArmy *army);
int16_t w2c_doSideProduction(W2cTurn *turn);
void w2c_humanProductionPhase(W2cTurn *turn, int16_t stage);

#endif
