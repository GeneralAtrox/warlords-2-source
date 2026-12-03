#ifndef WARLORDS2_CLASSIC_CITY_CONQUEST_H
#define WARLORDS2_CLASSIC_CITY_CONQUEST_H
#include "combat.h"

typedef enum { W2C_OCCUPY, W2C_PILLAGE, W2C_SACK, W2C_RAZE } W2cConquest;
int16_t w2c_cityPillageValue(const W2cTurn *turn, int city);
int16_t w2c_citySackValue(const W2cTurn *turn, int city);
int w2c_computerConquest(W2cTurn *turn, int city, int previous_owner);
int w2c_finishConquest(W2cTurn *turn, int city, W2cConquest decision);
#endif
