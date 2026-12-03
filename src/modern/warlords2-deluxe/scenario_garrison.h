#ifndef WARLORDS2_DELUXE_SCENARIO_GARRISON_H
#define WARLORDS2_DELUXE_SCENARIO_GARRISON_H
#include "scenario_world.h"
#include "assault.h"

typedef struct {
    uint8_t visibility[17472], routes[1200], dirty[81];
    /* DOS passes an incompletely initialized local record into the allocator.
       Callers comparing a recorded run can provide the incoming bytes. */
    void *context;
    void (*army_input)(void *context, W2DArmy *record, int neutral);
} W2DScenarioPosition;

int w2d_completeScenarioWorld(W2DScenario *s, W2DArmy *armies, W2DScenarioPosition *pos, uint32_t *seed);
int w2d_bestCityProductionType(const W2DCityRecord *city, int mode, const uint8_t traits[29][6], int advantage);
int w2d_chooseGarrisonProduction(W2DCityRecord *city, int mode, const uint8_t traits[29][6], int advantage);
int w2d_findNearestCityInRegion(const W2DScenario *s, W2DPoint origin, unsigned region);
void w2d_setInitialDiplomacy(uint8_t *state);
void w2d_setScenarioTurnOrder(uint8_t *state, uint32_t *seed);
#endif
