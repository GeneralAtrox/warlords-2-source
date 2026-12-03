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
    struct W2DSavedPlayer *player;
} W2DSavedCitySession;

int w2d_openSavedCitySession(const char *path, W2DSavedCitySession *session);
int w2d_readSavedCitySession(FILE *file, W2DSavedCitySession *session);
void w2d_freeSavedCitySession(W2DSavedCitySession *session);
int w2d_selectSavedCity(W2DSavedCitySession *session, int16_t index);
int w2d_loadArmySet(W2DSavedCitySession *session, const char *path);
int w2d_selectSavedArmy(W2DSavedCitySession *session, int16_t index);
int16_t w2d_moveSavedArmy(W2DSavedCitySession *session, int16_t x, int16_t y);
/* -1 for an unavailable engagement, 0 for a lost battle and 1 for a victory. */
int16_t w2d_attackSelectedSquare(W2DSavedCitySession *session, int16_t x, int16_t y);
int w2d_finishLocalConquest(W2DSavedCitySession *session, W2DConquestChoice choice);
void w2d_countCitiesBySide(const W2DCityRecord *cities, int16_t count, int16_t totals[8]);
int w2d_endSavedTurn(W2DSavedCitySession *session);
int w2d_beginSavedTurn(W2DSavedCitySession *session);
/* Returns 1 for orders, 2 for a pending hero offer, or 0 if the turn cannot start. */
int w2d_beginInstalledSavedTurn(W2DSavedCitySession *session, const char *install);
#endif
