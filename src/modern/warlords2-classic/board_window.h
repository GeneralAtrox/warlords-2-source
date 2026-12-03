#ifndef W2C_BOARD_WINDOW_H
#define W2C_BOARD_WINDOW_H

#include "turn.h"
typedef struct {
    char city[100][17], unit[29][21];
} W2cBoardNames;

int w2c_playBoardWindow(W2cTurn *turn, const char *army_file, const W2cBoardNames *names);
#endif
