#ifndef WARLORDS2_CLASSIC_GAME_DRAW_H
#define WARLORDS2_CLASSIC_GAME_DRAW_H

#include "board_graphics.h"
#include "groups.h"
#include "menu_bar.h"
#include "new_game.h"
#include "strategic_map.h"

/* The live game screen (WARLORD2.EXE 1.02 overlay 8065) over w2c_game. */
typedef struct {
    W2cUi *ui;
    W2cNewGame *game;
    W2cMenuBar bar;
    W2cBoardGraphics graphics;
    W2cMapColors colors;
    uint8_t strategic[W2C_STRATEGIC_W * W2C_STRATEGIC_H];  /* DS 581d */
    int16_t moves_total, moves_shown;                       /* DS 2ea6, 2ea8 */
    W2cGroupPanel panel;                                    /* DS 30f6 count, 6842 flags */
} W2cGameScreen;

/* 8611:006c: the 9 by 9 view at 3c04:017d/017f into (16, 30); nothing while
 * a computer side plays and 3c04:0x159 is clear. */
void w2c_gameDrawTactical(W2cGameScreen *s);
/* 834b:0000(1, 1, NULL). */
void w2c_gameDrawStrategic(W2cGameScreen *s);
/* 8065:0aeb and 0a9d: MARBLE under the army panel and right of it. */
void w2c_gameDrawArmyPanel(W2cGameScreen *s);
void w2c_gameDrawInfoPanel(W2cGameScreen *s);
/* 8065:0a6e: both maps black, before a hidden map's first turn. */
void w2c_gameBlankMaps(W2cGameScreen *s);
/* 8cc6:0952(full, quiet): "Turn n" and the shields of the sides in play
 * in turn order; otherwise the current side's slot lit and the last's put out. */
void w2c_gameDrawTurnStrip(W2cGameScreen *s, int full, int quiet);
/* 8065:0174 with its 8065:0519 and 545c:00aa. */
void w2c_gameButtonsAndMenus(W2cGameScreen *s);
/* 8065:0418. */
void w2c_gameButtonsGrey(W2cGameScreen *s);

#endif
