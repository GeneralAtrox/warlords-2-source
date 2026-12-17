#ifndef WARLORDS2_CLASSIC_TURN_H
#define WARLORDS2_CLASSIC_TURN_H

#include "army_movement.h"
#include "economy.h"

typedef enum {
    W2C_TURN_MEMORY_CHECK,
    W2C_DRAIN_INPUT,
    W2C_POLL_COMPUTER_GAME,
    W2C_CHECK_CITIES_SEEN,
    W2C_PLAY_TURN_MUSIC,
    W2C_BEGIN_COMPUTER_DISPLAY,
    W2C_COMPUTER_TURN,
    W2C_END_COMPUTER_DISPLAY,
    W2C_POLL_SOUND,
    W2C_HUMAN_TURN,
    W2C_CHECK_ELIMINATIONS,
    W2C_CHECK_VICTORY,
    W2C_WRITE_HISTORY = 13,
    W2C_DRAW_TURN_STRIP,
    W2C_ROLL_SIDE,
    W2C_BEGIN_SITE_REDRAW,
    W2C_REDRAW_SITE, /* argument is the site index */
    W2C_END_SITE_REDRAW,
    W2C_HUMAN_DIPLOMACY_AND_VISIBILITY,
    W2C_HUMAN_ARMY_PREPARATION,
    W2C_COMPUTER_PRESENTATION_AND_DIPLOMACY,
    W2C_COMPUTER_HERO_PREPARATION,
    W2C_COMPUTER_WITHOUT_CITY,
    W2C_COMPUTER_ARMY_PREPARATION,
    W2C_ROLL_RECRUIT_OFFSET,
    W2C_SHOW_FINAL_RESULT,
    W2C_SHOW_SURRENDER,
    W2C_HERO_PROMOTIONS,
    W2C_HERO_OFFER,
    W2C_HERO_MUSIC,
    W2C_SHOW_HERO_OFFER,
    W2C_OPEN_HOME_PRODUCTION,
    W2C_SHOW_PRODUCTION_REPORT,
    W2C_REFRESH_PRODUCTION_DISPLAY,
    W2C_TUTORIAL_PRODUCTION_MESSAGE,
    W2C_ROLL_DIPLOMACY,
    W2C_END_TURN_DISPLAY,
    W2C_END_TURN_REDRAW,
    W2C_END_HOTSEAT_DISPLAY,
    W2C_SHOW_COMPUTER_BATTLE,
    W2C_SHOW_ARMIES_SUNK
} W2cTurnEvent;

typedef struct W2cTurn {
    W2cArmyWorld *world;
    uint8_t *diplomacy;
    int16_t levels[8], active[8], order[8];
    int16_t order_index, new_round, random_order, displayed_side;
    uint16_t round;
    int16_t game_over, stop_flag, stop_after_computer, force_computer;
    /* The shuffle requests 0..7, nearby recruitment requests -1..1, and the hero offer returns a flag. */
    int16_t (*service)(struct W2cTurn *, W2cTurnEvent, int16_t argument);
    int16_t hide_sites, cities_owned[8];
    W2cPoint home[8], capitol[8];
    struct W2cCityProduction *production;
    const uint8_t *unit_traits; /* 29 rows, six bytes per unit type. */
    int16_t neutral_level, gold[8], enhanced[8];
    W2cEconomy economy;
    struct W2cRecruit *recruits;
    int16_t recruit_capacity, recruit_count;
    int16_t surrender_pending, surrender_shown, tutorial;
    uint8_t tutorial_flags;
    int16_t diplomacy_score[8];
    W2cSelectedArmy *selected_hero;
    struct W2cNewWorld *world_map;
    struct W2cComputer *computer;
    struct W2cRuinState *ruins;
    /* 3c04:0x159, the scenario word start_of_turn writes (8cc6:0028, 8cc6:0259); NULL keeps no copy. */
    uint8_t *view_exposed;
} W2cTurn;

void w2c_refreshMapOwners(W2cArmyWorld *world);
void w2c_flagPendingDiplomacy(W2cTurn *turn);
void w2c_setTurnOrder(W2cTurn *turn);
void w2c_nextSide(W2cTurn *turn);
int16_t w2c_heroFlightItems(W2cTurn *turn, int16_t hero);
void w2c_stackMovementMode(W2cTurn *turn);
int w2c_armyGroupCanFly(W2cTurn *turn, W2cSelectedArmy *const *armies, const int16_t *included, int16_t count);
int w2c_sinkUnsupportedArmies(W2cTurn *turn, W2cPoint tile);
void w2c_clearSingleArmyGroups(W2cTurn *turn);
int16_t w2c_heroDoubleMoveItems(W2cTurn *turn, int16_t army_index);
void w2c_resetMovement(W2cTurn *turn);
void w2c_fortifyStationaryArmies(W2cTurn *turn);
int w2c_selectNextArmy(W2cTurn *turn);
void w2c_noopNextSideHook(void);
/* 1.02 8c07:040e: the current side's nearest ready army to the last army position (computer->last_army). */
W2cSelectedArmy *w2c_findNextAvailableArmy(W2cTurn *turn);
int w2c_defendSelectedArmies(W2cTurn *turn);
int w2c_markSelectedArmiesDone(W2cSelection *selection);
void w2c_skipArmyGroup(W2cTurn *turn);
void w2c_moveAssignedGroups(W2cTurn *turn);
void w2c_scoreDiplomacy(W2cTurn *turn);
int w2c_moveHumanSelection(W2cTurn *turn, W2cPoint destination);
int w2c_stepSelectedGroup(W2cTurn *turn, uint8_t direction);
void w2c_endTurn(W2cTurn *turn);
void w2c_resetArmyOrderFlags(W2cTurn *turn);
void w2c_turnLoop(W2cTurn *turn);
int16_t w2c_getCityAt(const W2cTurn *turn, W2cPoint tile);
int16_t w2c_getNearestCityAt(const W2cTurn *turn, W2cPoint origin, int16_t owner, int16_t visible_only);
void w2c_countCitiesOwned(W2cTurn *turn);
void w2c_repositionCapitol(W2cTurn *turn, int16_t side);
void w2c_disembarkCityArmies(W2cTurn *turn);
void w2c_updateSiteTiles(W2cTurn *turn, int16_t side);

#endif
