#ifndef WARLORDS2_CLASSIC_UI_KEY_DISPATCH_H
#define WARLORDS2_CLASSIC_UI_KEY_DISPATCH_H

#include <stdint.h>

/* Keys and buttons (17be and 1a0a, WARLORD2.EXE 1.02) in block form.
 * keys is ds:0x155c, the buttons Enter presses, ended by 0. */

/* 17be:0001: Lets Enter press another button than before. */
void w2c_rebindEnterButton(int16_t old, int16_t fresh, uint8_t *keys);
/* 17be:0037: Whether Enter presses this button. */
int16_t w2c_isEnterButton(int16_t button, const uint8_t *keys);
/* 17be:03ef: A key no button of an open dialog wants: Escape and Delete cancel (button 1), others beep. */
int16_t w2c_handleModalDialogKey(int16_t key, const uint8_t *menu_locked, uint8_t *pressed);
/* 17be:0430: Whether a key is Ctrl-W. */
int16_t w2c_isCtrlWKey(int16_t key);
/* 17be:0444: The map keys while no dialog is open: digits move the army, arrows move the view. 0 for another key. */
int16_t w2c_dispatchGameScreenShortcut(int16_t key, const uint8_t *in_game, const uint8_t *menu_locked);
/* 17be:0e26: Presses the chosen button; a button that is hidden or switched off beeps. */
void w2c_triggerKeyboardButtonPress(int16_t hold, const uint8_t *buttons, uint8_t *pressed, uint8_t *held);
/* 1a0a:0005: Draws a button; in a dialog the one Enter presses gets a double rounded frame. */
void w2c_drawGraphicUiControl(int32_t place, const uint8_t *button, const uint8_t *menu_locked,
    const uint8_t *keys);

#endif
