#ifndef WARLORDS2_CLASSIC_GAME_WORLD_H
#define WARLORDS2_CLASSIC_GAME_WORLD_H

#include "startup.h"
#include "random.h"
#include "sites.h"
#include "new_world.h"
#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "hero_inventory.h"
#include "groups.h"
#include <stddef.h>

/* The one Classic world a program plays: the scenario segment (3c04), the
 * map words and overlay, the army records and the rule blocks connected to
 * them. Loaded from <scenario>.SCN/.MAP/.RD/.ITM or a SAVE\SAVEn.DAT. */

enum { W2C_GAME_CELLS = W2C_MAP_WIDTH * W2C_MAP_HEIGHT, W2C_GAME_CITIES = 100, W2C_GAME_SITES = 40 };

typedef struct W2cGame {
    uint8_t scenario[12001], *overlay, *terrain, types[W2C_UNIT_TYPES * W2C_TYPE_BYTES];
    uint16_t *tiles;
    uint8_t defence[W2C_GAME_CITIES], traits[W2C_UNIT_TYPES * 6], diplomacy[80], fly[W2C_UNIT_TYPES];
    W2cCity cities[W2C_GAME_CITIES];
    W2cSite sites[W2C_GAME_SITES];
    uint8_t site_contents[W2C_GAME_SITES], site_guards[W2C_GAME_SITES], item_pool[4 + 26 * 50];
    W2cRuinState ruins;
    size_t item_pool_bytes;
    W2cItem items[22];
    W2cCityProduction production[W2C_GAME_CITIES];
    W2cSelectedArmy *armies;
    W2cTurn turn;
    W2cArmyWorld world;
    W2cSelection selection;
    W2cMovement movement;
    W2cSearch rules;
    W2cRandom random_state;
    W2cNewWorld new_world;
    W2cComputer computer;
    W2cCombat combat;
    W2cHeroBattleRecords hero_records;
    W2cPathCache cache;
    int16_t *weights;
    int saved_opponent_records;
    /* Set by the program before w2c_gameConnect. */
    int16_t (*service)(W2cTurn *, W2cTurnEvent, int16_t);
    void (*notify)(W2cSelection *, W2cOrderEvent);
} W2cGame;

extern W2cGame w2c_game;

/* The map-sized blocks and the 1000 army records; 0 when out of memory. */
int w2c_gameAllocate(void);
/* A whole file of exactly length bytes; prefix + ext for a scenario file. */
int w2c_gameReadFile(const char *path, void *data, size_t length);
int w2c_gameReadScenarioFile(const char *prefix, const char *ext, void *data, size_t length);
/* <prefix>.ITM, the item pool; a missing file is no items. */
int w2c_gameReadItems(const char *prefix);
int w2c_gameInMap(W2cPoint p, int margin);
/* The dice as the rules ask for them (1 die of faces, plus adjustment). */
int16_t w2c_gameRoll(void *context, int16_t faces, int16_t adjustment);
/* SAVE\SAVEn.DAT: the scenario segment, map words, armies, overlay,
 * exploration and the opponents' battle records. */
int w2c_gameReadSave(const char *path);
/* Checks and connects what was read. A new game (saved 0) also runs the
 * start of play: 7bab:0cfe's side fixes, the computer cards (CARDS\ beside
 * army_path's folder), 5db9:0519, turn order, the first side and 79fa:0000.
 * prepared: the scenario segment already had w2c_prepareScenarioData. */
int w2c_gameConnect(W2cSearchEdition edition, int saved, int prepared, const char *army_path);

#endif
