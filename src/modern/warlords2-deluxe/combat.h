#ifndef WARLORDS2_DELUXE_COMBAT_H
#define WARLORDS2_DELUXE_COMBAT_H

#include "orders.h"

enum { W2D_MAX_ATTACKERS = 8, W2D_MAX_DEFENDERS = 32, W2D_MAX_CASUALTIES = 40 };
/* The original arrays contain eight attacking slots or 32 defending slots. */
typedef struct {
    int8_t count, types[W2D_MAX_DEFENDERS], strength[W2D_MAX_DEFENDERS];
    int8_t hits[W2D_MAX_DEFENDERS], alive[W2D_MAX_DEFENDERS];
} W2DCombatSide;

typedef struct {
    W2DCombatSide attackers, defenders;
    int16_t large_dice, tutorial, attacker_human, defender_side, unopposed;
    uint8_t casualties, losses[W2D_MAX_CASUALTIES]; /* 0 defender, 1 attacker. */
    uint32_t seed;
} W2DBattle;

typedef enum {
    W2D_BATTLE_STATISTICS, W2D_BATTLE_HISTORY, W2D_BATTLE_REMOVE, W2D_BATTLE_SYNC,
    W2D_BATTLE_COUNT_CITIES, W2D_BATTLE_ARMY_TOTALS, W2D_BATTLE_CITY_TOTALS,
    W2D_BATTLE_SET_OWNER, W2D_BATTLE_REFRESH, W2D_BATTLE_DRAW, W2D_BATTLE_DRAW_SECOND,
    W2D_BATTLE_REQUEST_REFRESH, W2D_BATTLE_CITY_RECORD, W2D_BATTLE_GOLD,
    W2D_BATTLE_CITY_OWNER, W2D_BATTLE_REBUILD_MAP, W2D_BATTLE_CITY_ACTION,
    W2D_BATTLE_CAPTURE_HISTORY, W2D_BATTLE_LOOT_MESSAGE,
    W2D_BATTLE_AFTER_REWARDS, W2D_BATTLE_OCCUPATION_DIALOG
} W2DBattleEvent;

typedef struct {
    W2DArmy *attackers[W2D_MAX_ATTACKERS], *defenders[W2D_MAX_DEFENDERS];
    int16_t attacker_side;
    uint8_t tile_class, original_flags;
    void *context;
    /* Services run synchronously. REMOVE, SYNC and SET_OWNER report delivery. */
    void (*event)(void *, W2DBattleEvent, W2DPoint, int16_t, W2DArmy *);
} W2DFieldRoster;

void w2d_srand(uint32_t *seed, uint16_t value);
int16_t w2d_rand(uint32_t *seed);
int16_t w2d_xDice(uint32_t *seed, int16_t count, int16_t faces, int16_t modifier);
int16_t w2d_runFight(W2DBattle *battle);
void w2d_clearArmyRecord(W2DArmy *army);
int16_t w2d_getCityAt(const W2DCity *cities, int16_t count, int16_t x, int16_t y);
/* Requires staged combat strengths/hits and matching original roster order.
 * Returns -1 before touching state for unsupported orders, cities or heroes,
 * 0 for a defender victory and 1 for an attacker victory. */
int16_t w2d_resolveFieldEncounter(W2DArmyOrders *orders, int16_t move_result,
                                  W2DBattle *battle, W2DFieldRoster *roster);
#endif
