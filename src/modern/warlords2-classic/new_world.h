#ifndef WARLORDS2_CLASSIC_NEW_WORLD_H
#define WARLORDS2_CLASSIC_NEW_WORLD_H

#include "sites.h"

typedef struct W2cNewWorld {
    uint8_t region[100], neighbour[100][6], cost[100][6];
    int16_t target[8], exposed[8];
    W2cPoint viewport;
    uint8_t *explored, *overlay, *unit_traits;
    uint8_t viewport_dirty[81];
    int16_t human_advantage, diplomacy_enabled, expose_on_human_turn;
    int16_t military_advisor; /* 3c04:0x12c, the game option */
} W2cNewWorld;

void w2c_resetScenarioCities(uint8_t scenario[12001]);
/* 7bab:0194 end: each side the scenario lacks (word 0x137+2i zero) is named
 * "Not used" (strcpy: the rest of its 20 bytes stays) at level 3. */
void w2c_markUnusedSides(uint8_t scenario[12001]);
/* After 7bab:0194's read: 623c:0000 on the cities, then the unused sides. */
void w2c_prepareScenarioData(uint8_t scenario[12001]);

void w2c_initSeen(W2cStartup *start, W2cNewWorld *world);
void w2c_loadSideExploration(W2cTurn *turn);
void w2c_revealWorldWhenCitiesSeen(W2cTurn *turn);
void w2c_saveSideExploration(W2cTurn *turn);
/* 1.02 8611:1055 (8611:0f6f is the same with edge 1): bit d set for neighbour d hidden, edge << d off the map. */
int16_t w2c_hiddenNeighbourMask(const uint8_t *overlay, W2cPoint position, int16_t previous_view);
int16_t w2c_selectionHiddenNeighbourMask(const uint8_t *overlay, W2cPoint position, int16_t previous_view, int16_t edge);
int w2c_humanRouteTileVisible(const W2cTurn *turn, W2cPoint tile);
void w2c_fillVisibilityGaps(uint8_t *overlay);
int16_t w2c_cityApproachCost(const W2cMovement *movement, int16_t city, W2cPoint *best, int16_t long_range);
int16_t w2c_selectCityNeighbours(const W2cMovement *movement, int16_t city, uint8_t neighbours[6],
                                 uint8_t costs[6]);
void w2c_buildCityNeighbours(W2cStartup *start, W2cNewWorld *world);
int16_t w2c_nearestRegionCity(const W2cStartup *start, const W2cNewWorld *world, W2cPoint point,
                              int16_t region);
void w2c_allocateCityRegions(W2cStartup *start, W2cNewWorld *world);
void w2c_startAI(W2cStartup *start, W2cNewWorld *world);
int w2c_startNewWorld(W2cStartup *start, W2cSiteSetup *sites, W2cNewWorld *world);

#endif
