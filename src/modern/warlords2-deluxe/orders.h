#ifndef WARLORDS2_DELUXE_ORDERS_H
#define WARLORDS2_DELUXE_ORDERS_H
#include "army.h"

typedef enum {
    W2D_ANNOUNCE_GROUP, W2D_MOVE_STEP, W2D_MOVE_ARRIVAL, W2D_UPDATE_ARMY,
    W2D_UPDATE_RELATIONS, W2D_INVALID_ORDER, W2D_UPDATE_ORDER_VIEW,
    W2D_UPDATE_ORDER_PANEL, W2D_FINISH_ORDER_VIEW
} W2DOrderEvent;

typedef struct {
    W2DArmyMap *map;
    const int16_t *player_levels, *player_modes;
    const int8_t *army_priorities; /* Nine owner rows of 29 unit types. */
    uint8_t *relations;            /* DOS row stride is eight, indexed by tile owner. */
    W2DArmy *occupants[8];
    int16_t group_count, group_points, affordable, bonus, status;
    int16_t announce_computer, announce_all;
    W2DPoint encounter;
    /* DOS reads one record before the ruin array when a ruin tile has no entry. */
    int8_t missing_ruin_kind;
    /* At 100 accepted steps DOS reads one byte beside its cost buffer. */
    uint8_t cost_tail_scratch;
    void *context;
    void (*event)(void *, W2DOrderEvent, int16_t, int16_t, W2DArmy *);
} W2DArmyOrders;

W2DArmy *w2d_collectArmiesAt(W2DArmyOrders *orders, int16_t x, int16_t y, int16_t *count);
void w2d_dispatchArmyRouteSteps(W2DArmyOrders *orders, const W2DMove *move, int16_t steps);
void w2d_syncSelectedArmyGroup(W2DArmyOrders *orders);
int16_t w2d_executeArmyRoute(W2DArmyOrders *orders, const W2DMove *move);
int16_t w2d_orderSelectedArmy(W2DArmyOrders *orders, int16_t x, int16_t y, int16_t quiet);
#endif
