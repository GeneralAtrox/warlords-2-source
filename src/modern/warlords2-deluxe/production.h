#ifndef WARLORDS2_DELUXE_PRODUCTION_H
#define WARLORDS2_DELUXE_PRODUCTION_H
#include "victory.h"

typedef struct {
    int16_t army, city, unit_type, destination, kind;
} W2DProductionReport;

typedef struct {
    W2DVictory *world;
    int16_t capacity; /* Available army record storage, at most 1,000 in Deluxe. */
    int16_t strength_bonus;
    W2DArmy scratch; /* The original allocator preserves two unrelated flag fragments. */
    void *context;
    void (*send)(void *, int16_t command, int16_t record);
    void (*refresh_panel)(void *);
    int16_t current_view;
    void (*draw_square)(void *, W2DPoint position);
    int16_t report_count;
    W2DProductionReport reports[100];
    const uint8_t *items, *roads;
    /* The original turn routine reads a reused stack word before its first enemy check. */
    int16_t initial_standard_block;
} W2DProduction;

int16_t w2d_findCityProductionSlot(const W2DCityRecord *city, int16_t type);
int w2d_findOpenCitySquare(const W2DArmyMap *map, const uint8_t *city, W2DPoint *at);
void w2d_applyCityProduction(W2DProduction *p);
void w2d_chooseCityProduction(W2DProduction *p, int16_t slot);
void w2d_stopCityProduction(W2DProduction *p);
int16_t w2d_cityProductionInput(W2DProduction *p, int16_t type, int16_t control, uint32_t buttons);
int16_t w2d_prepareNewArmy(W2DProduction *p, W2DArmy *army, int16_t *index);
void w2d_rebuildOccupancy(W2DProduction *p);
void w2d_installNewArmy(W2DProduction *p, int16_t index, const W2DArmy *record);
int16_t w2d_recruitCityArmy(W2DProduction *p, int16_t city, W2DPoint position, int16_t destination);
int w2d_installAllyArmy(W2DProduction *p, W2DPoint at, int type, uint8_t strength, uint8_t movement);
/* Computer recruits leave their timer at zero until the strategic production pass. */
int w2d_standardPlantedAt(const W2DProduction *p, int side, W2DPoint *at);
int w2d_isCityVector(const W2DArmy *army);
int w2d_isArmyInTransit(const W2DArmy *army);
void w2d_advanceComputerProductionTimers(W2DProduction *p);
/* Production phase for a displayed human player, including deliveries to cities and planted standards.
 * A negative result means the supplied phase is outside the supported slice. */
int16_t w2d_runLocalCityProduction(W2DProduction *p, int16_t game_turn);
#endif
