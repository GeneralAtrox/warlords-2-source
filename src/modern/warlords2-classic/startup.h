#ifndef WARLORDS2_CLASSIC_STARTUP_H
#define WARLORDS2_CLASSIC_STARTUP_H

#include "recruitment.h"
#include "search.h"

enum { W2C_UNIT_TYPES = 29, W2C_TYPE_BYTES = 62 };
typedef struct {
    W2cTurn *turn;
    W2cCity *cities;
    uint8_t *defence;
    const uint8_t *unit_records;
    int16_t distribute_cities;
    int16_t (*die)(void *context, int16_t faces, int16_t adjustment);
    void *context;
} W2cStartup;

void w2c_armytypeLookup(const uint8_t *records, int16_t unit, uint8_t result[W2C_TYPE_BYTES]);
void w2c_buildArmyMoveFlags(const uint8_t *records, uint8_t traits[W2C_UNIT_TYPES * 6]);
void w2c_setCityTiles(W2cArmyWorld *world, W2cPoint tile, int side);
int16_t w2c_cityProductionCount(const W2cCityProduction *city);
int16_t w2c_cityComputeDefence(const W2cCityProduction *city);
void w2c_sortCityProduction(W2cCityProduction *city, const uint8_t *records);
void w2c_setupCityProduction(W2cStartup *startup);
void w2c_setupCapitals(W2cStartup *startup);
void w2c_diplomacyInit(W2cTurn *turn, int16_t enabled);
void w2c_setupGarrisons(W2cStartup *startup);

#endif
