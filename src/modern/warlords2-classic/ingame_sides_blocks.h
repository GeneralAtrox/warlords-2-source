#ifndef WARLORDS2_CLASSIC_INGAME_SIDES_BLOCKS_H
#define WARLORDS2_CLASSIC_INGAME_SIDES_BLOCKS_H

#include <stdint.h>

/* The sides and sound dialog inside a game (64d2, WARLORD2.EXE 1.02).
 * layout is ds:0xac4: level names, the two tick boxes, then where everything goes; labels is ds:0xc0c. */

/* 64d2:0000: Opens the dialog. */
void w2c_openInGameSidesDialogBlock(int16_t from_game, uint8_t *menu_locked, uint8_t *opened_from);
/* 64d2:0034: Closes the dialog: back to the game, or on with the turns when it was opened between turns. */
void w2c_closeInGameSidesDialog(uint8_t *menu_locked, const uint8_t *opened_from);
/* 64d2:0067: Shows the buttons of the sides that play; sound switches only with a sound card. */
void w2c_setInGameSidesLooks(const uint8_t *drivers, const uint8_t *active);
/* 64d2:0137: Draws one side's row, all of them (-1) or only the sound switches (-2). */
void w2c_drawInGameSidesList(int16_t only, int16_t clear_row, const uint8_t *scenario, const uint8_t *layout,
    const uint8_t *labels, const uint8_t *flags, const uint8_t *speech_off);
/* 64d2:04cc: Human or computer. */
void w2c_cycleInGameSideControl(int16_t side, uint8_t *switches);
/* 64d2:0508: Switches a side's enhanced play. */
void w2c_toggleInGameSideEnhanced(int16_t side, uint8_t *switches);
/* 64d2:053f: Switches whether a computer side is watched. */
void w2c_toggleInGameSideObserve(int16_t side, uint8_t *switches);
/* 64d2:0576: Switches music, effects or speech and saves the three switches. */
void w2c_toggleAndSaveSoundOptions(int16_t which, uint8_t *flags, uint8_t *speech_off, uint8_t *work);

#endif
