#ifndef WARLORDS2_CLASSIC_SCENARIO_LOAD_H
#define WARLORDS2_CLASSIC_SCENARIO_LOAD_H

#include "new_game.h"

/* The data steps behind Begin (WARLORD2.EXE 1.02a 7ba0:0199 and what runs
 * under it) and the setup screen's file work, on W2cNewGame.scenario_data
 * ("3c04", the whole <scenario>.SCN). Offsets below are 3c04 offsets. */

enum {
    W2C_SCN_ALL_COMPUTER = 0x116,   /* "I am the Greatest" */
    W2C_SCN_RANDOM_MAP = 0x120,     /* DS 28ec copied in by 7ba0:0000 */
    W2C_SCN_TUTORIAL = 0x12e,       /* opt_tutorial */
    W2C_SCN_STARTED = 0x130,        /* cleared by start_game_from_setup */
    W2C_SCN_CITY_COUNT = 0x157b,
    W2C_SCN_CITIES = 0x157d,        /* 0x41-byte records: +0 x, +2 y, +0x15 owner */
    W2C_SCN_CAPITALS = 0x189        /* per side 0x14 bytes: +0 x, +2 y of its capital */
};

int w2c_scnWord(const W2cNewGame *game, int offset);
void w2c_scnSetWord(W2cNewGame *game, int offset, int value);

/* 7ba0:0199 first half: <scn>\<scn>.SCN, 12001 bytes, into scenario_data.
 * 0 when it can't be read (the original stops with a fatal error). */
int w2c_scnRead(const char *install, W2cNewGame *game);
/* 7ba0:0328: <scn>\<scn>.MAP (34944 bytes) and .RD (17472 bytes). They are
 * the game screen's; here they are only checked to be there and whole. */
int w2c_scnCheckMap(const char *install, const W2cNewGame *game);
/* 623c:0000: clears the play fields of the 100 city records and copies each
 * city's owner (+0x15) into +0x2f. */
void w2c_scnResetCities(W2cNewGame *game);
/* 7ba0:0199 end: sides the scenario lacks are named "Not used", level 3. */
void w2c_scnMarkUnused(W2cNewGame *game);
/* city_at (1.02a 8287:044a): the city whose top-left is at or one up-left
 * of (x, y), or -1. */
int w2c_scnCityAt(const W2cNewGame *game, int x, int y);

/* sides[] back into the side fields of scenario_data (names as strcpy). */
void w2c_newGameEncodeSides(W2cNewGame *game);

/* 7ba0:228e: the ten options into DATA\OPTIONS.DAT (FILE.DAT group 0x43). */
int w2c_writeOptions(const char *install, const int16_t options[W2C_GAME_OPTIONS]);
/* 796c:03d9 list 7: how many leader cards CARDS\<K|L|W>nnn.DSC exist for a
 * computer level, counting from 000 until one is missing (at most 30). */
int w2c_leaderCards(const char *install, int level);

#endif
