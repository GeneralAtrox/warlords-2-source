#ifndef WARLORDS2_CLASSIC_START_LOOP_H
#define WARLORDS2_CLASSIC_START_LOOP_H

#include "menu_bar.h"
#include "new_game.h"

/* 545c:0427: reads UDB\UDB.CUR (the four shortcut ids) and finds each in
 * UDB\UDB.DAT. Without UDB.CUR the shortcuts stay as they are. */
void w2c_udbLoad(W2cUi *ui, W2cShortcuts *shortcuts);
/* 545c:030a: copies each shortcut's two pictures from MENUBUTT.PCK (43)
 * into BUTTON.PCK (4), the large at DS 0x4ae[i], the small at 0x4be[i];
 * an empty slot takes the blank pair at DS 0x49e and 0x4a6. */
void w2c_udbCompose(W2cUi *ui, const W2cShortcuts *shortcuts);
/* 545c:02fb: load, then compose. */
void w2c_udbApply(W2cUi *ui, W2cShortcuts *shortcuts);
/* 18a9:01f9 up to its call of the start screen (7f77:0000): no side in
 * play, the shortcut buttons, screen 1 joined with the menu bar's area (3)
 * set to the bar and enabled. */
int w2c_startLoop(W2cUi *ui, W2cNewGame *game, const W2cMenuBar *bar);

#endif
