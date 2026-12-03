#ifndef WARLORDS2_CLASSIC_PRODUCTION_H
#define WARLORDS2_CLASSIC_PRODUCTION_H

#include "turn.h"

typedef struct W2cCityProduction {
    int8_t units[4], time[4], strength[4], movement[4], cost[4];
    int16_t income;
    int8_t current, remaining, active;
    int16_t vectoring;
    W2cPoint vector_target;
} W2cCityProduction;

int16_t w2c_citySlotOfType(const W2cCityProduction *city, int16_t unit);
void w2c_applyCityProductionChoice(W2cCityProduction *city, int16_t selected_unit);
void w2c_selectCityProductionSlot(W2cCityProduction *city, int16_t slot, int16_t *selected_unit);
void w2c_stopCityProduction(W2cCityProduction *city, int16_t *selected_unit);
int16_t w2c_cityIsBuilding(const W2cCityProduction *city);
int16_t w2c_gameTurn(const W2cTurn *turn);
void w2c_vectorCityTo(W2cTurn *turn, int16_t city, int16_t destination);
int16_t w2c_citiesVectoringTo(const W2cTurn *turn, int16_t destination, int16_t sources[100]);
int16_t w2c_setCityProduction(W2cTurn *turn, int16_t city, int16_t unit, int16_t vectoring, int16_t target);
int16_t w2c_deliveryDestinationAt(const W2cTurn *turn, W2cPoint tile);
void w2c_handleCityDeliveryClick(W2cTurn *turn, int16_t source, W2cPoint tile);
int16_t w2c_bestProductionFor(W2cTurn *turn, int16_t city, int16_t mode, int16_t target, int16_t inspect);
W2cSelectedArmy *w2c_allocateArmy(W2cTurn *turn);
void w2c_markArmyTile(W2cArmyWorld *world, const W2cSelectedArmy *army);
W2cSelectedArmy *w2c_cityProduceArmy(W2cTurn *turn, int16_t city, W2cPoint tile, int16_t vector);
void w2c_produceGarrison(W2cTurn *turn, int16_t city);
void w2c_doNeutralProduction(W2cTurn *turn);

#endif
