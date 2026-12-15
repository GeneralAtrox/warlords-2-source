#ifndef WARLORDS2_CLASSIC_GAME_SCREEN_H
#define WARLORDS2_CLASSIC_GAME_SCREEN_H

#include "new_game.h"
#include "ui_kit.h"

typedef enum { W2C_GAME_QUIT, W2C_GAME_CLOSED, W2C_GAME_MISSING, W2C_GAME_NEW } W2cGameResult;

/* From Begin (7bab:0cfe's world part) or a loaded game (7721:0414) to the
 * game screen: game_screen_start (8065:0000) and the turn loop up to the
 * first human turn, then the screen's events. Quit and New Game ask first
 * (7721:0000 and 7721:019d through the OK/Cancel box); New Game's OK goes
 * back to the start screen (W2C_GAME_NEW). About is 7721:0084's panel. */
W2cGameResult w2c_runGame(W2cUi *ui, W2cNewGame *game);

#endif
