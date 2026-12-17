#ifndef WARLORDS2_CLASSIC_ARMY_MOVEMENT_H
#define WARLORDS2_CLASSIC_ARMY_MOVEMENT_H

#include "army_orders.h"

typedef struct {
    W2cPoint position;
    uint8_t type;
    uint16_t rich, revealed_to;
} W2cSite;
typedef enum {
    W2C_HIDE_POINTER,
    W2C_SHOW_POINTER,
    W2C_FAST_ANIMATION,
    W2C_BIOS_TICKS,
    W2C_AI_STEP,
    W2C_REVEAL_TILE,
    W2C_REDRAW_TILE,
    W2C_ANIMATE_STEP,
    W2C_CLOCK,
    W2C_POLL,
    W2C_REFRESH_ARMY,
    W2C_REFRESH_STATUS,
    W2C_REFRESH_PANEL
} W2cMoveEvent;
typedef struct W2cArmyWorld {
    W2cSelection *selection;
    W2cSelectedArmy *armies;
    int16_t army_count, group_count;
    uint16_t *tiles; /* Writable backing store for movement->map.tiles. */
    const uint8_t *diplomacy, *can_fly;
    const int8_t *strength; /* Nine owner rows of 29 unit types. */
    W2cSelectedArmy *tile_armies[8];
    int16_t sea_change;
    W2cPoint encounter;
    W2cSite *sites;
    int16_t site_count;
    uint32_t (*event)(struct W2cArmyWorld *, W2cMoveEvent, W2cPoint);
    int16_t player_level; /* The error-sound branch reads the side's level directly. */
    int16_t army_capacity; /* DOS reserves 1,000 slots. Free slots have owner 255. */
} W2cArmyWorld;

W2cSelectedArmy *w2c_armiesAtTile(W2cArmyWorld *world, W2cPoint tile, int16_t *count);
W2cSelectedArmy *w2c_updateVacatedTile(W2cArmyWorld *world, W2cPoint tile);
/* 1.02 1b62:0e9b: an empty hook the original calls while placing a stack. */
void w2c_noopPlaceStackHook(void);
void w2c_placeStackAtStep(W2cArmyWorld *world, const W2cMove *move, int16_t steps);
void w2c_spendSeaChangeMoves(W2cArmyWorld *world);
int16_t w2c_siteAt(const W2cArmyWorld *world, W2cPoint tile);
int16_t w2c_canUseLastMovePoint(const W2cArmyWorld *world, int16_t remaining);
int16_t w2c_walkPath(W2cArmyWorld *world, const W2cMove *move);
int16_t w2c_moveStack(W2cArmyWorld *world, W2cPoint destination, int16_t silent);

#endif
