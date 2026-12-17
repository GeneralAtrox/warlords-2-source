#ifndef WARLORDS2_CLASSIC_NEW_GAME_H
#define WARLORDS2_CLASSIC_NEW_GAME_H

#include "random.h"
#include "ui_data.h"
#include <stdint.h>

/* The choices Classic's new-game screens make, kept for the step that starts
 * the game (WARLORD2.EXE 1.02 7bab:0cfe start_game_from_setup, then
 * 8065:0000 game_screen_start). The start screen picks the scenario (New
 * Scenario) or a random map (Random Map); Begin loads the scenario ("Creating
 * the strategic map") and opens the player setup screen, where each side's
 * player and level, its name and leader, and the ten game options are set.
 * See docs/NEWGAME.md.
 *
 * "3c04" is the scenario segment: the whole <scenario>.SCN (12001 bytes) as
 * 7bab:0194 reads it. The setup screens change only the side fields below in
 * it; sides[] holds the same values decoded, and is what a game start reads. */

enum { W2C_SIDES = 8, W2C_GAME_OPTIONS = 10, W2C_OPT_RAZING = 10, W2C_OPTION_CAPACITY = 11, W2C_SCENARIO_BYTES = 12001 };

typedef enum { W2C_HUMAN = 0, W2C_COMPUTER = 1 } W2cController;

/* Computer level; 3 marks a side that does not play this game. */
typedef enum { W2C_KNIGHT = 0, W2C_LORD = 1, W2C_WARLORD = 2, W2C_NOT_PLAYING = 3 } W2cLevel;

typedef struct {
    char name[21];      /* 3c04:side*0x14, 20 bytes; "Not used" for sides out of play */
    int body, edge;     /* 3c04:0xa0, 0xb0: the side's two colours */
    int in_play;        /* 3c04:0x137: the scenario has this side */
    int controller;     /* 3c04:0xd0: W2cController */
    int level;          /* 3c04:0xc0: W2cLevel */
    int leader;         /* 3c04:0xe0: the leader's card, CARDS\<K|L|W><leader>.CRD */
} W2cSideChoice;

/* OPTIONS.DAT order (7bab:223b), DS 23b4 in 1.02. The first six affect the
 * difficulty rating. Neutral cities is 0 Average, 1 Strong, 2 Active; the
 * others are 0 off, 1 on. */
enum {
    W2C_OPT_NEUTRAL_CITIES, W2C_OPT_DIPLOMACY, W2C_OPT_QUESTS, W2C_OPT_HIDDEN_MAP,
    W2C_OPT_VIEW_ENEMIES, W2C_OPT_VIEW_PRODUCTION, W2C_OPT_INTENSE_COMBAT, W2C_OPT_QUICK_START,
    W2C_OPT_MILITARY_ADVISOR, W2C_OPT_RANDOM_TURNS
};

/* The start screen's Random Map settings (buttons 104 to 113, 1.02a DS
 * 28ee to 2903; random_panel.c). Sliders 0 to 3 are Water, Hills, Cities
 * and Forest. */
typedef struct {
    int value[4];       /* DS 28f4: slider position 0 to 6 (buttons 106-109) */
    int chosen[4];      /* DS 28fc: 1 = the position counts, 0 = random "(?)" (110-113) */
    int terrain;        /* DS 28ee: DATA\TERRAIN.DAT record, "Terrain type" (104) */
    int allies;         /* DS 28f0: "Cities can produce allies" 0 No, 1 Yes (105) */
} W2cRandomMap;

typedef struct {
    int scenario;               /* SCENARIO.DAT index of the chosen scenario */
    W2cScenario record;         /* its record */
    int random_map;             /* Random Map chosen instead (DS 28c8 in 1.02) */
    W2cRandomMap random;
    W2cSideChoice sides[W2C_SIDES];
    int16_t options[W2C_OPTION_CAPACITY];
    int all_computer;           /* "I am the Greatest": every side a computer Warlord */
    uint8_t scenario_data[W2C_SCENARIO_BYTES]; /* 3c04 as loaded by Begin */
    int loaded;                 /* scenario_data and sides[] are filled */
    int quote;                  /* QUOTES.DAT quote to show, or -1 for a random one */
    W2cRandom random_state;     /* the original's dice: quotes, random characters */
    int from_save, save_slot;   /* loaded by Load Game from SAVE\SAVEn.DAT */
    char save_path[600];        /* that file, read again whole by the game screen */
} W2cNewGame;

/* Reads <scenario>\<scenario>.SCN of game->record as 7bab:0194 does: the
 * whole 12001 bytes (w2c_scnRead), then the core's w2c_prepareScenarioData
 * (city reset, "Not used" sides), then adopts it. Returns 0 if the file can't
 * be read whole. */
int w2c_newGameLoad(const char *install, W2cNewGame *game);
/* sides[] and all_computer from scenario_data; marks the game loaded. */
void w2c_newGameAdopt(W2cNewGame *game);
/* sides[] from the side fields of scenario_data. */
void w2c_newGameDecodeSides(W2cNewGame *game);

/* How a new-game screen ended. */
typedef enum {
    W2C_SCREEN_DONE,        /* left the normal way (OK, Done ...) */
    W2C_SCREEN_START_GAME,  /* the setup screen's Begin: the game would start */
    W2C_SCREEN_MAIN_MENU,   /* the setup screen's Main Menu: back to the start screen */
    W2C_SCREEN_QUIT,        /* Quit from the Game menu or Ctrl+Q */
    W2C_SCREEN_CLOSED,      /* the window closed, or a headless run ended */
    W2C_SCREEN_MISSING,     /* a data file could not be read */
    W2C_SCREEN_CANCELLED    /* a dialog's Cancel: closed, nothing kept */
} W2cScreenResult;

#endif
