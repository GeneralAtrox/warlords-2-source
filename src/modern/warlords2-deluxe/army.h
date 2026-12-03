#ifndef WARLORDS2_DELUXE_ARMY_H
#define WARLORDS2_DELUXE_ARMY_H
#include "movement.h"

/* Fields used by movement in the original 22-byte army record. */
typedef struct {
    W2DPoint position;
    int8_t type, owner;
    uint8_t byte6;
    int8_t movement;
    uint8_t bytes8to11[4];
    uint16_t flags;
    uint8_t bytes14to17[4];
    W2DPoint order;
} W2DArmy;
typedef struct { W2DPoint position; int8_t kind; } W2DRuin;
typedef struct {
    W2DPoint points[W2D_PATH_LENGTH], end;
    int16_t length, index;
} W2DArmyRoute;
typedef enum {
    W2D_BEGIN_MAP_UPDATE, W2D_COMPUTER_MOVE, W2D_QUERY_MAP_SQUARE, W2D_DRAW_MAP_SQUARE,
    W2D_QUERY_SECOND_VIEW, W2D_DRAW_SECOND_VIEW, W2D_END_MAP_UPDATE
} W2DArmyMapEvent;
typedef struct {
    W2DPathfinder *finder;
    uint8_t *tiles;
    W2DArmy *armies, *selected, *group[8];
    const W2DRuin *ruins;
    const uint8_t *type_transport;
    int16_t army_count, ruin_count, group_mode, map_update, water_change;
    W2DArmyRoute route;
    void *context;
    int16_t (*visit_view)(void *, W2DArmyMapEvent, int16_t, int16_t, int16_t);
} W2DArmyMap;

void w2d_buildArmyRoutePreview(W2DArmyRoute *route, W2DPoint from, const uint8_t *directions);
W2DArmy *w2d_clearVacatedArmyTile(W2DArmyMap *map, int16_t x, int16_t y);
void w2d_relocateSelectedArmies(W2DArmyMap *map, int16_t x, int16_t y);
void w2d_finishArmyMoveTile(W2DArmyMap *map, int16_t status, int16_t bonus);
int16_t w2d_getRuinAt(const W2DRuin *ruins, int16_t count, int16_t x, int16_t y);
int16_t w2d_canUseLastArmyMove(const W2DArmyMap *map, int16_t points);
void w2d_finishLocalArmyOrder(W2DArmyMap *map);
#endif
