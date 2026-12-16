#ifndef WARLORDS2_CLASSIC_LANE8_D_UI_H
#define WARLORDS2_CLASSIC_LANE8_D_UI_H

#include <stdint.h>

/* The button dispatcher, the event loop, the text prompt field and the help pop-ups (17be, 18a9, 7b4c, 54bd and
 * 7ecb, WARLORD2.EXE 1.02) in block form. work and event are the caller's scratch memory. */

/* 17be:04d8: Runs the routine of a button number (100..496); other numbers do nothing. selected is what
 * ds:0x5e62 points at, the selected group. */
void w2c_dispatchButtonCallback(int16_t button, const uint8_t *selected);
/* The second half of the table (0x140 on). */
void lane8_d_dispatchLaterButton(int16_t button);

/* 18a9:000e: Runs the screen until a key or button a routine takes ends it. flags are the words at ds:0x166a
 * (a dialog is open, a button is held, -, a button was let go), busy those at ds:0x1172, pressed ds:0x4c3e. */
void w2c_runUiEventLoop(uint8_t *flags, const uint8_t *busy, uint8_t *pressed, uint8_t *event);

/* 7b4c:037c: Lets the prompt's text be typed in its box (ds:0x236c), then puts the box's buttons back.
 * prompt is ds:0x58ce, laid out as dialog_stock_ops.h says. */
void w2c_activateTextPromptField(const uint8_t *box, const uint8_t *prompt);

/* 54bd:0000: Right click: finds the button in WARLORD2.HLP and shows its two lines, or the game's own help for
 * it. busy is ds:0x1174, set while a pop-up is up. */
void w2c_showButtonContextHelp(int16_t button, uint8_t *busy, uint8_t *work);

/* 54bd:00df: The help for a game control at x, y: an army type of the side's (1..4), a type to buy (5..24), a
 * user button (33..36), a stack slot (37..44) or a fighting order slot (45..71). side is ds:0xe98, types the
 * scenario from 3c04:0x1592 on (65 bytes a side). */
void w2c_showGameControlHelp(int16_t control, int16_t x, int16_t y, const uint8_t *side, const uint8_t *types,
    uint8_t *busy);

/* 7ecb:06de: Draws a formatted help page at x, y from the file at path: fonts (#F, #H, #T), texts (#C, #L, #R)
 * and pictures (#G), up to #E. origin is ds:0x5c28; text is what the file holds. */
void w2c_drawFormattedHelpFile(uint32_t path, int16_t x, int16_t y, uint8_t *origin, uint8_t *text, uint8_t *work);

#endif
