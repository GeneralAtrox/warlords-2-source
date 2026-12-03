#ifndef WARLORDS2_DELUXE_SAVED_PLAYER_H
#define WARLORDS2_DELUXE_SAVED_PLAYER_H
#include "saved_city.h"
#include "orders.h"
#include "strategy.h"
#include "computer_hero.h"

enum { W2D_COMPUTER_OPENING = 4, W2D_COMPUTER_PLANNING = 5, W2D_COMPUTER_HERO_TARGET = 6, W2D_COMPUTER_HERO_ORDERED = 7,
       W2D_COMPUTER_SITE_ARRIVAL = 8, W2D_COMPUTER_MOVE_RESULT = 9, W2D_COMPUTER_STANDING_ORDERS = 10, W2D_COMPUTER_NEUTRAL_ORDERS = 11,
       W2D_COMPUTER_NEUTRAL_BATTLE = 12, W2D_COMPUTER_NEUTRAL_MOVED = 13, W2D_COMPUTER_NEUTRAL_RESULT = 14, W2D_COMPUTER_POST_NEUTRAL = 15, W2D_COMPUTER_POST_PRODUCTION = 16 };

typedef struct W2DSavedPlayer {
    uint8_t *state, *roads, *visibility;
    W2DRuin ruins[40];
    uint8_t attributes[29][6], transport[29];
    int16_t modes[8];
    W2DArmyOrders orders;
    W2DPathfinder finder;
    uint32_t seed;
    int ready, turn_dialog;
    uint8_t hero_movement, hero_strength, hero_female;
    int16_t hero_city;
    char hero_name[20];
    void (*tutorial_page)(void *context, int page);
    void *tutorial_context;
    W2DUnitBonuses battle_units[29];
    int16_t production_costs[29];
    W2DBattle last_battle;
    int tutorial_city_victory_seen;
    W2DComputerPlan *plans;
    int16_t computer_posture[8];
    W2DComputerHeroes computer_heroes;
    W2DPoint standing_cursor;
    uint8_t city_routes[1200];
    uint8_t unit_movement[29], unit_strength[29];
    int income_exceeds_upkeep;
    int16_t unit_training_turns[29], unit_production_upkeep[29];
    int16_t income_balance;
    void *mission_scratch_context;
    int (*mission_slot_one_scratch)(void *context);
    int16_t hero_offer_price;
} W2DSavedPlayer;

int16_t w2d_savedWord(const uint8_t *data);
int w2d_selectArmyGroup(W2DSavedCitySession *session, int16_t index);
void w2d_prepareGroupMovement(W2DSavedCitySession *session, int count);
void w2d_freeSavedPlayer(W2DSavedPlayer *player);
int w2d_bindLocalPosition(W2DSavedCitySession *session, const char prefix[8]);
int w2d_bindArmySet(W2DSavedCitySession *session, const uint8_t records[29][62]);
int w2d_recruitComputerOpeningHero(W2DSavedCitySession *s, const char *install);
int w2d_enterFirstSide(W2DSavedCitySession *session);
int w2d_buildArmyMovementAttributes(const uint8_t records[29][62], uint8_t attributes[29][6]);
int w2d_dropHeroItems(W2DSavedCitySession *session, int army_index);
int16_t w2d_countHeroFlightItems(const uint8_t *game_state, int16_t army_index);
#endif
