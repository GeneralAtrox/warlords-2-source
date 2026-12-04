#ifndef WARLORDS2_CLASSIC_GAME_DIALOGS_H
#define WARLORDS2_CLASSIC_GAME_DIALOGS_H

#include "menu_bar.h"
#include "new_game.h"

/* The two dialogs the player setup screen opens. Each saves the screen under
 * it, runs until closed and puts the screen back (54f6:0000 / 069c) before
 * returning W2C_SCREEN_DONE; the setup screen then redraws what the original
 * redraws after it (7ba0:0000 with (0, 0, 0, 1); after Setup Side's OK also
 * the side's panel, 7ba0:0639(side, 1)). They leave the dialog's button set
 * in ui (JOIN.DAT screen 4 or 27): the setup screen takes its own back.
 *
 * Game Options (Edit Options, 1.02a 7ba0:0cf9, 12a7, 12cf, 15d2, 1655, 1699,
 * 16cb): the ten options and the three presets, changing game->options.
 * Setup Side (a side's portrait or Character box, 7ba0:16ef, 1810 ...): the
 * side's name and leader, changing game->sides[side] and the side's fields in
 * game->scenario_data (OK keeps, Cancel restores). A side the scenario lacks
 * opens nothing (the original redraws the sides, 7ba0:041b, instead).
 * Neither dialog can be quit: with a dialog open every key but Enter and Esc
 * dings (17c0:0064 with DS 167e set). */
W2cScreenResult w2c_runGameOptions(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game);
W2cScreenResult w2c_runSetupSide(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game, int side);

/* The event loop (18a9:000e) while a dialog is open: buttons act on release
 * over them, Esc and Enter act for the given buttons when they are normal
 * (look 1), capital letters are ignored and other keys ding. Returns the
 * button id acted on, or W2C_DIALOG_CLOSED. */
enum { W2C_DIALOG_CLOSED = -2 };
int w2c_dialogNextButton(W2cUi *ui, W2cMenuBar *bar, int esc_button, int enter_button);

/* WAR2 --dialog SPEC, for proofs: opens one dialog straight after start-up on
 * Erythea: "options", or "side N" with N the side, optionally followed by
 * knight, lord, warlord or unused to make it a computer side first (spaces
 * may be written as ':' so the spec stays one argument). */
W2cScreenResult w2c_dialogProof(W2cUi *ui, W2cNewGame *game, const char *spec);

#endif
