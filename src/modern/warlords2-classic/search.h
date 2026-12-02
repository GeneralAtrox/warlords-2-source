#ifndef WARLORDS2_CLASSIC_SEARCH_H
#define WARLORDS2_CLASSIC_SEARCH_H

#include "movement.h"

/* Classic 1.02a retains the path-search rules from 1.02. */
typedef enum { W2C_CLASSIC_102 = 0, W2C_CLASSIC_111 = 1, W2C_CLASSIC_102A = 2 } W2cSearchEdition;
typedef struct {
    W2cPoint position;
    uint8_t owner;
} W2cCity;
typedef struct W2cSearch {
    W2cSearchEdition edition;
    int16_t random_map, hidden_map, computer_turn, radius, sea_penalty;
    /* Classic 1.02 carries the last scan-neighbor cost in CX into the tracer. */
    int16_t last_neighbor_cost;
    /* Human hidden-map flags use row-major tile order with bit 5 visible. */
    const uint8_t *visibility;
    const W2cCity *cities;
    int16_t city_count, current_side, cities_marked, marked_city;
    int16_t terrain_side; /* Last side whose movement costs were built. */
    const int16_t *random_move_cost; /* Twelve costs indexed by Classic terrain class. */
} W2cSearch;

void w2c_setLegal(W2cMovement *system, W2cMove *move, int16_t distance);
int16_t w2c_doScan(W2cMovement *system, W2cMove *move, int16_t pass);
void w2c_generatePath(W2cMovement *system, W2cMove *move);
int16_t w2c_inPortCity(const W2cTerrainMap *map, W2cPoint tile);
void w2c_resetCity(W2cMovement *system, int16_t index, int16_t entering);
void w2c_resetLegal(W2cMovement *system, W2cMove *move, int16_t entering);
void w2c_setTerrain(W2cMovement *system, int16_t player, int16_t forced);

#endif
