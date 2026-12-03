#ifndef WARLORDS2_DELUXE_ASSAULT_H
#define WARLORDS2_DELUXE_ASSAULT_H
#include "combat.h"
#include "strategy.h"

/* Binary game data. Uninterpreted city bytes survive capture and updates. */
typedef struct { uint8_t bytes[65]; } W2DCityRecord;
typedef struct {
    int16_t personal[4], army[4], enemy_penalty, ability;
} W2DUnitBonuses;
typedef struct {
    W2DCityRecord *cities;
    int16_t city_count, gold[8], bonus_cap, game_turn;
    uint8_t medal_excluded[29]; /* Fourth offset in each six-byte unit attributes record. */
    W2DCity *movement_cities; /* Writable city list used by the pathfinder. */
    int16_t camera[6]; /* top, left, bottom, right, centre x, centre y */
    const W2DUnitBonuses *units; /* 29 entries indexed by unit type. */
} W2DAssaultState;

typedef void (*W2DSendLossTable)(void *context, int16_t side, const uint8_t *table);
void w2d_recordBattleCasualties(uint8_t *game, const W2DArmy *army_base,
                               const W2DBattle *battle, const W2DFieldRoster *roster,
                               const uint8_t *unit_flags, W2DSendLossTable send, void *context);
int16_t w2d_battleTerrain(const W2DTerrainTable *terrain, int16_t x, int16_t y);
void w2d_setCityTileOwner(uint8_t *tiles, const W2DCityRecord *city, int16_t side);
/* Resolve an ordinary city assault from a selected army/group at the encounter.
 * Uses the army records and game tables to build both sides. Returns -1 before
 * changes for an unsupported order, missing city or hero, else 1/0 for victory/loss.
 * Includes the last approach move, camera and post-battle active army selection. */
int16_t w2d_resolveCityAssault(W2DArmyOrders *orders, int16_t result, W2DBattle *battle,
                               W2DFieldRoster *roster, W2DAssaultState *state);
int16_t w2d_resolveLocalBattle(W2DArmyOrders *orders, int16_t result, W2DBattle *battle,
                                    W2DFieldRoster *roster, W2DAssaultState *state, uint8_t *game_state,
                                    W2DComputerPlan *plans, W2DPoint target, int check_only);
int16_t w2d_resolveNeutralArmyBattle(W2DArmyOrders *orders, W2DBattle *battle, W2DFieldRoster *roster,
                                     W2DAssaultState *state, uint8_t *game_state, W2DComputerPlan *plans);
int16_t w2d_heroItemStrength(const uint8_t *state, int16_t army);
int w2d_predictCityVictory(W2DArmyOrders *orders, W2DAssaultState *state, W2DPoint city,
                           int repetitions, int large_dice, uint8_t *game_state, uint32_t *seed);
int16_t w2d_heroItemCommand(const uint8_t *state, int16_t army);
void w2d_awardHeroExperience(uint8_t *state, const W2DArmy *army, int16_t amount);
#endif
