#ifndef WARLORDS2_CLASSIC_USER_BUTTONS_DIALOG_H
#define WARLORDS2_CLASSIC_USER_BUTTONS_DIALOG_H

#include <stdint.h>

/* The four buttons a player fills with menu commands (545c, WARLORD2.EXE 1.02). shortcuts, ds:0x3fa2, is
 * the four commands and then the four places in UDB.DAT they came from. slot, ds:0x55a, is the one being filled. */

/* 545c:0000: Opens the dialog. */
void w2c_openUserButtonsDialog(uint8_t *menu_locked);
/* 545c:0032: Keeps the choices and shows the new buttons. */
void w2c_closeUserButtonsDialog(void);
/* 545c:0053: The chosen button gets the command at that place. */
void w2c_assignUserButtonCommand(int16_t place, const uint8_t *slot, uint8_t *shortcuts);
/* 545c:0072: A press of one of the four buttons is the shortcut key of its command. */
void w2c_invokeUserButton(int16_t button, const uint8_t *shortcuts, const uint8_t *playing,
    const uint8_t *menu_locked);
/* 545c:00aa: Greys the buttons whose command is off now. */
void w2c_updateUserButtonLooks(const uint8_t *shortcuts);
/* 545c:00e9: Chooses the button to fill. */
void w2c_selectUserButtonSlot(int16_t button, uint8_t *slot);
/* 545c:0101: All of the dialog's buttons can be pressed: OK, the 21 commands and the four places. */
void w2c_setUserButtonsDialogLooks(void);
/* 545c:014a: Draws the commands and the four buttons as they are now. */
void w2c_drawUserButtonsDialog(int16_t again, const uint8_t *slot, uint8_t *shortcuts, const uint8_t *layout,
    uint8_t *work);
/* 545c:03f8: The name of a button's command, for its help. */
void w2c_getUserButtonHelpTitle(int16_t button, const uint8_t *shortcuts, uint8_t *title, uint8_t *work);
/* 545c:047b: Writes the four choices to UDB.CUR. */
void w2c_udbSave(const uint8_t *shortcuts);
/* 545c:04ac: Reads a command's record of UDB.DAT: its menu number, name and picture. */
int16_t w2c_readUdbCommandName(int16_t index, uint8_t *record, uint8_t *work);

#endif
