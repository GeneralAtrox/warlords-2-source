#ifndef WARLORDS2_CLASSIC_CITY_CONQUEST_H
#define WARLORDS2_CLASSIC_CITY_CONQUEST_H
#include "combat.h"

typedef enum { W2C_OCCUPY, W2C_PILLAGE, W2C_SACK, W2C_RAZE } W2cConquest;
void w2c_makeCityRuins(W2cTurn *turn, int city);
int16_t w2c_cityPillageValue(const W2cTurn *turn, int city);
int16_t w2c_citySackValue(const W2cTurn *turn, int city);
int16_t w2c_sackCity(W2cTurn *turn, int city);
int16_t w2c_pillageCity(W2cTurn *turn, int city);
void w2c_cityApplySack(W2cTurn *turn, int city);
void w2c_cityApplyPillage(W2cTurn *turn, int city);
void w2c_computerSackCity(W2cTurn *turn, int city);
void w2c_computerPillageCity(W2cTurn *turn, int city);
int w2c_computerConquest(W2cTurn *turn, int city, int previous_owner);
int w2c_finishConquest(W2cTurn *turn, int city, W2cConquest decision);
typedef enum { W2C_ASSAULT_OCCUPIED, W2C_ASSAULT_RETAINED, W2C_ASSAULT_RAZED } W2cAssaultConquest;
int w2c_computerRazeCity(W2cTurn *turn, int city, int any_neighbours);
W2cAssaultConquest w2c_assaultConquest(W2cTurn *turn, int city, int flags, int objectives);
#endif
