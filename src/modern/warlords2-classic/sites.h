#ifndef WARLORDS2_CLASSIC_SITES_H
#define WARLORDS2_CLASSIC_SITES_H
#include "startup.h"
#include "random.h"
#include <stddef.h>

typedef struct {
    W2cSite *sites;
    W2cItem *items;
    uint8_t *contents, *guards;
    const uint8_t *item_file;
    size_t item_bytes;
    W2cRandom *random;
} W2cSiteSetup;

typedef struct W2cRuinState {
    uint8_t *contents, *guards;
    int16_t guardian_strength[10];
} W2cRuinState;

int16_t w2c_selectedTemple(const W2cTurn *turn);
int16_t w2c_selectedRuin(const W2cTurn *turn);
typedef enum { W2C_RUIN_NONE, W2C_RUIN_EMPTY, W2C_RUIN_ITEM, W2C_RUIN_GOLD,
               W2C_RUIN_ALLIES, W2C_RUIN_HERO_LOST } W2cRuinResult;
W2cRuinResult w2c_searchRuin(W2cTurn *turn, int16_t *reward);
W2cRuinResult w2c_visitRuinAfterMarch(W2cTurn *turn, int16_t *reward);
void w2c_createAllyArmy(W2cTurn *turn, int type, W2cPoint position);
typedef struct {
    int16_t temple, temple_distance, site, site_distance;
} W2cHeroRuinTargets;
typedef struct {
    W2cHeroRuinTargets ruins;
    int16_t city, city_distance, item, item_distance;
} W2cHeroTargets;
int w2c_computerCanSearchSite(const W2cTurn *turn, int site, int army);
uint16_t w2c_templeFlag(const W2cTurn *turn, int temple);
extern char w2c_computerDebugText[0x40];
void w2c_findComputerRuin(W2cTurn *turn, int slot, const int16_t heroes[6], W2cHeroRuinTargets *targets);
int w2c_chooseComputerHeroGoal(W2cTurn *turn, const W2cHeroTargets *targets, int current_city);
int w2c_issueComputerRuinOrder(W2cTurn *turn, int hero_index, int site, int current_city);
/* 1.02 6087:0b75: orders the hero's stack to attack city `target` and marches it. */
void w2c_sendComputerHeroAssault(W2cTurn *turn, int hero_index, int current_city, int target);
void w2c_findHeroEnemyCity(W2cTurn *turn, int hero_index, int16_t *city, int16_t *range);
int w2c_findScoutAssault(W2cTurn *turn, int army, W2cPoint nearby);
int w2c_findRuinAllySearch(W2cTurn *turn, int army, W2cPoint *frontier, int16_t *priority, W2cPoint *target);
void w2c_followRuinAllies(W2cTurn *turn, W2cPoint position);
int16_t w2c_revealComputerSearchStep(W2cTurn *turn, W2cPoint position);
int16_t w2c_blessArmiesAtTemple(W2cTurn *turn, int16_t site);
int16_t w2c_itemReserved(const W2cItem *item);
void w2c_markRichSites(W2cTurn *turn, W2cSiteSetup *sites);
int w2c_loadItemPool(W2cSiteSetup *sites, int16_t reserved);
void w2c_rankSiteGuardians(const uint8_t *types, uint8_t *rich, uint8_t *distant, uint8_t *nearby, int16_t nr,
                           int16_t nd, int16_t nn);
int w2c_setupRandomSites(W2cStartup *startup, W2cSiteSetup *sites);
#endif
