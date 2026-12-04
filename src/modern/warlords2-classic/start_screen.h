#ifndef WARLORDS2_CLASSIC_START_SCREEN_H
#define WARLORDS2_CLASSIC_START_SCREEN_H

#include "new_game.h"
#include "ui_kit.h"

/* Classic's first screen after the opening (WARLORD2.EXE 1.02a 7f6f:011e
 * sets it up, 18ac:000f runs it): the menu bar, the four big buttons (New
 * Scenario, Load Game, Random Map, Begin) and the chosen scenario's name
 * and picture. See docs/STARTSCREEN.md. */

typedef enum {
    W2C_START_QUIT,      /* Quit from the Game menu or Ctrl+Q */
    W2C_START_CLOSED,    /* the window was closed, or a headless run ended */
    W2C_START_MISSING,   /* a data file could not be read */
    W2C_START_GAME       /* the setup screen's Begin: game holds the choices */
} W2cStartResult;

/* Runs the screen on an open UI until it is left. Music plays when asked
 * (never headless). New Scenario and Begin run the new-game screens, which
 * fill in game. Screens not rebuilt yet are reported on stdout. */
W2cStartResult w2c_runStartScreen(W2cUi *ui, W2cNewGame *game, int music);

#endif
