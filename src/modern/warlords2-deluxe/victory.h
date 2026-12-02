#ifndef WARLORDS2_DELUXE_VICTORY_H
#define WARLORDS2_DELUXE_VICTORY_H
#include "assault.h"

typedef enum { W2D_OCCUPY = 1, W2D_PILLAGE, W2D_SACK, W2D_RAZE } W2DConquestChoice;
typedef enum {
    W2D_VICTORY_CONTROL,
    W2D_VICTORY_DRAW_CONTROLS,
    W2D_VICTORY_BUTTON,
    W2D_VICTORY_DELAY,
    W2D_VICTORY_HELP,
    W2D_VICTORY_INPUT,
    W2D_VICTORY_CLOSE,
    W2D_VICTORY_MAP_PANEL,
    W2D_VICTORY_RAZE_MESSAGE,
    W2D_VICTORY_NEWS,
    W2D_VICTORY_PRODUCTION_PANEL,
    W2D_VICTORY_COMMAND,
    W2D_VICTORY_NOTICE,
    W2D_VICTORY_PRODUCTION_LOSSES,
    W2D_VICTORY_TREASURY,
    W2D_VICTORY_RAZE_DRAW,
    W2D_VICTORY_COMMIT
} W2DVictoryEvent;
typedef struct {
    int16_t count, total, remaining, types[3], gold[3];
} W2DProductionLoss;
typedef struct {
    /* DOS stores the selected unit type in selected_slot. Multiple slots can share it. */
    int16_t mode, action, city, x, y, selected_slot, open_windows;
} W2DProductionPanel;
typedef struct {
    W2DAssaultState *game;
    W2DArmyMap *map;
    uint32_t *seed;
    const int16_t *unit_costs, *player_levels; /* Signed cost at +30 of a 62-byte unit record. */
    int16_t side, city, previous_owner, razing_allowed, active, show_ui, network;
    int16_t quest_hero, quest_type, quest_city, raze_visible;
    int16_t penalties[8], initial_lookup_cost; /* Initial DOS lookup-buffer cost for malformed slots. */
    W2DProductionLoss loss;
    W2DProductionPanel panel;
    void *context;
    void (*event)(void *, W2DVictoryEvent, int16_t, int16_t);
} W2DVictory;

int16_t w2d_beginConquest(W2DVictory *v, int16_t side, int16_t previous_owner, int16_t city);
int16_t w2d_countCityProduction(const W2DCityRecord *city);
int16_t w2d_cityProductionLevel(const W2DCityRecord *city);
int16_t w2d_findPillageAmount(const W2DVictory *v, int16_t city);
int16_t w2d_findSackAmount(const W2DVictory *v, int16_t city);
void w2d_pillageProduction(W2DVictory *v, int16_t city);
void w2d_sackProduction(W2DVictory *v, int16_t city);
int16_t w2d_razeCityMap(W2DVictory *v, int16_t x, int16_t y);
void w2d_msgRaze(W2DVictory *v, int16_t side, int16_t city, int16_t penalty);
void w2d_msgSack(W2DVictory *v, int16_t side, int16_t city, int16_t penalty);
void w2d_msgPillage(W2DVictory *v, int16_t side, int16_t city, int16_t penalty);
void w2d_sendRazeOrder(W2DVictory *v, int16_t side, int16_t city, int16_t newly_captured);
void w2d_sendPillageOrder(W2DVictory *v, int16_t side, int16_t city);
void w2d_sendSackOrder(W2DVictory *v, int16_t side, int16_t city);
void w2d_chooseOccupy(W2DVictory *v);
void w2d_openOccupiedProduction(W2DVictory *v);
void w2d_choosePillage(W2DVictory *v);
void w2d_chooseSack(W2DVictory *v);
void w2d_chooseRaze(W2DVictory *v);
uint8_t w2d_victoryLegal(W2DVictory *v);
/* SAGE event types are 5 for a key, 9 for a clicked control and 18 for delegated input.
 * The event dispatcher processes actionable control IDs; the menu supplies legality separately. */
int16_t w2d_victoryEvent(W2DVictory *v, int16_t type, int16_t value);
#endif
