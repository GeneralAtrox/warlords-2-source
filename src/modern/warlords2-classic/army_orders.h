#ifndef WARLORDS2_CLASSIC_ARMY_ORDERS_H
#define WARLORDS2_CLASSIC_ARMY_ORDERS_H

#include "movement.h"

typedef struct {
    W2cPoint position, destination;
    int8_t movement_points;
    uint8_t type, owner;
    uint16_t flags;
    int8_t base_movement, strength, home_city, experience, upkeep;
    uint8_t orders, vector, arrival, reserved;
} W2cSelectedArmy;

typedef struct {
    W2cPoint points[W2C_PATH_LENGTH], endpoint;
    int16_t count, cursor, affordable;
} W2cRoutePreview;

typedef enum { W2C_ORDER_REJECTED, W2C_REDRAW_ORDERS, W2C_REFRESH_DISPLAY } W2cOrderEvent;

typedef struct W2cSelection {
    W2cMovement *movement;
    W2cSelectedArmy *leader, *armies[8];
    int16_t status, bonus, multiple, group_movement_points;
    W2cPoint viewport;
    W2cRoutePreview preview;
    void (*mouse_position)(struct W2cSelection *, W2cPoint *);
    int (*tile_visible)(struct W2cSelection *, W2cPoint);
    void (*notify)(struct W2cSelection *, W2cOrderEvent);
} W2cSelection;

void w2c_setMoveData(const W2cSelection *selection, W2cMove *move);
void w2c_projectRoute(W2cRoutePreview *preview, W2cPoint start, const uint8_t *path);
void w2c_setSelectedArmyDestination(W2cSelection *selection, int16_t large_map, int16_t refresh);
int w2c_orderSelectedArmyToTile(W2cSelection *selection, W2cPoint visible_tile, int16_t refresh);

#endif
