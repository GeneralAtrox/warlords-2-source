#ifndef WARLORDS2_CLASSIC_HUMAN_ORDERS_H
#define WARLORDS2_CLASSIC_HUMAN_ORDERS_H

#include "city_conquest.h"
#include "sites.h"
#include "turn.h"

/* The human player's orders (WARLORD2.EXE 1.02), shared by WAR2's game
 * screen and W2START's board window. Each changes the game and returns what
 * happened; none draws. Addresses are the original's handlers. */

/* What holds the orders back: a computer battle waiting for its result, or
 * the choice for a city the human just captured. */
typedef enum { W2C_ORDERS_OPEN, W2C_ORDERS_BATTLE, W2C_ORDERS_CAPTURE } W2cOrdersState;
W2cOrdersState w2c_humanOrdersState(const W2cTurn *turn);
/* The captured city's choice (city_occupy, city_pillage, city_sack, city_raze). */
int w2c_orderConquest(W2cTurn *turn, W2cConquest choice);

/* 8c07:019b: the nearest army still to move. 1 when a stack is selected. */
int w2c_orderNext(W2cTurn *turn);
/* 8065:0ed7: with no stack, Next; else 8c07:0393 (marked done, then Next). */
int w2c_orderSkip(W2cTurn *turn);
/* 8c07:03a6: the stack defends, then Next. 0 with no stack. */
int w2c_orderDefend(W2cTurn *turn);
/* 1c8c:01fd towards destination: w2c_moveStack's result (0 with no stack).
 * W2START's board window also fights what the move ran into (attack 1). */
int w2c_orderMove(W2cTurn *turn, W2cPoint destination, int attack);
/* 1c8c:04c4: Move All. */
void w2c_orderMoveAll(W2cTurn *turn);
/* 1c8c:041f: one step in direction 0..7 (N, NE, E, SE, S, SW, W, NW). */
int w2c_orderStep(W2cTurn *turn, int direction);
/* 8065:0fe9: the stack's route is cleared. 1 when it had one. */
int w2c_orderClearRoute(W2cTurn *turn);
/* 1b62:08b3(1, 1): nothing selected. */
int w2c_orderDeselect(W2cTurn *turn);
/* 1b62:0405 for one click: the side's stack at tile is selected. */
int w2c_orderSelectAt(W2cTurn *turn, W2cPoint tile);
/* 1c8c:0007: a route to a known tile (the stack's own tile clears it). */
int w2c_orderRoute(W2cTurn *turn, W2cPoint tile);

/* The stack panel (89e0): Join All 0a55, Separate 0a99, a portrait's
 * group 0910 and one army in or out 0963. 0 with no stack. */
typedef enum { W2C_GROUP_JOIN, W2C_GROUP_SPLIT, W2C_GROUP_SELECT, W2C_GROUP_TOGGLE } W2cGroupOrder;
int w2c_orderGroup(W2cTurn *turn, W2cGroupOrder order, int slot);

/* A hero's item dropped or taken, or the standard planted (7563:09f7). */
typedef enum { W2C_HERO_DROP, W2C_HERO_TAKE, W2C_HERO_PLANT } W2cHeroOrder;
int w2c_orderHero(W2cTurn *turn, int hero, W2cHeroOrder order, int item);

/* -1 with no temple under the stack, else the armies blessed. */
int w2c_orderBless(W2cTurn *turn);
W2cRuinResult w2c_orderSearchRuin(W2cTurn *turn, int16_t *reward);
/* -1 when no quest can be asked for here, 0 none given, 1 given. */
int w2c_orderRequestQuest(W2cTurn *turn);
/* 6536:0000 (Search): a temple blesses a stack without a hero; a hero
 * searches a ruin (found, value the reward). A hero at a temple or a sage
 * gets the original's dialog. value is the armies blessed or the reward. */
typedef enum { W2C_SEARCH_NONE, W2C_SEARCH_BLESSED, W2C_SEARCH_RUIN, W2C_SEARCH_TEMPLE,
               W2C_SEARCH_SAGE } W2cSearchOrder;
W2cSearchOrder w2c_orderSiteSearch(W2cTurn *turn, int16_t *value, W2cRuinResult *found);

/* The side's own city; and one whose production can be sent elsewhere. */
int w2c_ownCity(const W2cTurn *turn, int city);
int w2c_canOrderDelivery(const W2cTurn *turn, int city);
/* Production slot 0..3, or slot -1 to stop. 0 when refused. */
int w2c_orderProduction(W2cTurn *turn, int city, int slot, int16_t *choice);
/* Delivery to the city or standard near tile (the city's own tile recruits locally). */
int w2c_orderDelivery(W2cTurn *turn, int city, W2cPoint tile);
/* 8065:2074: End Turn; the computer sides play up to the next human turn. */
int w2c_orderEndTurn(W2cTurn *turn);

/* 18a9:0896's mode for the mouse pointer: 1 over the strategic map, else for a left click on the
 * tactical map (w2c_mapClickMode with no Shift, Ctrl or Alt held), and 740d:0000 doing it. */
typedef enum {
    W2C_CLICK_NONE = 0, W2C_CLICK_STRATEGIC = 1, W2C_CLICK_SAIL = 2, W2C_CLICK_CITY = 3, W2C_CLICK_DRAG = 4,
    W2C_CLICK_SELECT = 5, W2C_CLICK_MOVE = 6, W2C_CLICK_SITE = 7, W2C_CLICK_ATTACK = 8,
    W2C_CLICK_ADVISOR = 9, W2C_CLICK_ATTACK_ALLY = 10, W2C_CLICK_ROUTE = 11
} W2cClickMode;
W2cClickMode w2c_mapClickMode(const W2cTurn *turn, W2cPoint tile);
/* The same with the BIOS keyboard flags (0:0x417): Shift 3 (advisor), Ctrl 4 (select), Alt 8 (route). */
W2cClickMode w2c_mapClickModeModifiers(const W2cTurn *turn, W2cPoint tile, uint8_t bios_mods);
/* Selects, moves (1c8c:01fd) or attacks (67cc:0000); other modes change nothing. */
W2cClickMode w2c_orderMapClick(W2cTurn *turn, W2cPoint tile);

#endif
