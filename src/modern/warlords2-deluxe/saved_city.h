#ifndef WARLORDS2_DELUXE_SAVED_CITY_H
#define WARLORDS2_DELUXE_SAVED_CITY_H
#include "production.h"
#include <stdio.h>

/* Opening a local Deluxe save at its standing city/army state. */
typedef struct {
    W2DProduction production;
    W2DVictory world;
    W2DAssaultState game;
    W2DArmyMap map;
    int16_t levels[8];
    int16_t turn;
    char scenario[17];
} W2DSavedCitySession;

int w2d_openSavedCitySession(const char *path, W2DSavedCitySession *session);
int w2d_readSavedCitySession(FILE *file, W2DSavedCitySession *session);
void w2d_freeSavedCitySession(W2DSavedCitySession *session);
int w2d_selectSavedCity(W2DSavedCitySession *session, int16_t index);
#endif
