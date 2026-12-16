#ifndef WARLORDS2_CLASSIC_MENU_BAR_OPS_H
#define WARLORDS2_CLASSIC_MENU_BAR_OPS_H

#include <stdint.h>

/* The menu bar (2372 and 7ae8, WARLORD2.EXE 1.02) in block form.
 * bar is the bar's record: menus and commands by far address, then how many there are of each. state is ds:0x6f6b. */

/* 2372:0002: Makes this the menu bar, with nothing open. */
void w2c_resetMenuBarState(int32_t place, uint8_t *bar, const uint8_t *menus, uint8_t *current, uint8_t *state);
/* 2372:0428: Follows the mouse over the bar and the open menu. */
void w2c_menuTrackMouseHover(uint8_t *state);
/* 2372:0c98: The item under the light when it can be chosen, else the menu's first that can. */
int16_t w2c_menuSelectedEnabledItem(int16_t menu, const uint8_t *menus, const uint8_t *item);
/* 2372:0ce7: Ticks one item of a menu, or with item 0 all of them. */
void w2c_menuSetItemCheckedByIndex(int16_t menu, int16_t item, int16_t on, const uint8_t *tables, uint8_t *menus);
/* 2372:0d78: Ticks the items that give a command. */
void w2c_menuSetCommandChecked(int16_t command, int16_t on, const uint8_t *tables, uint8_t *menus,
    const uint8_t *commands);
/* 2372:0e17: Lets one item of a menu be chosen, or with item 0 all of them. */
void w2c_menuSetItemEnabledByIndex(int16_t menu, int16_t item, int16_t on, const uint8_t *tables, uint8_t *menus);
/* 2372:0f9f: Whether an item that gives this command can be chosen. */
int16_t w2c_isMenuCommandEnabled(int16_t command, const uint8_t *tables, const uint8_t *menus,
    const uint8_t *commands);
/* 2372:122f: Starts the menu bar. */
void w2c_initMenuBar(uint32_t place, int32_t colours, uint8_t *colour_routine, const uint8_t *tables,
    uint8_t *menus, uint8_t *state);
/* 2372:1286: Lets every item be chosen: one bit an item, counting neither rules (%) nor key names (&). */
void w2c_layoutMenuDropdowns(const uint8_t *tables, uint8_t *menus, const uint8_t *segment);
/* 2372:049b: Measures and draws an open menu and notes where each item starts. */
void w2c_menuOpenDropdown(int16_t menu, uint8_t *menus, const uint8_t *segment, uint8_t *open, uint8_t *item_tops,
    const uint8_t *tick, uint8_t *work);
/* 2372:13e9: Does nothing. */
void w2c_noopMenuHook(void);
/* 7ae8:0198: The game's menu bar, ds:0x1cac; none for another number. */
uint32_t w2c_mainMenuDescriptor(int16_t which);
/* 7ae8:0000: The key that gives a menu command; 0 for none. */
int16_t w2c_shortcutKeyForMenuCommand(int16_t command, const uint8_t *bar, const uint8_t *commands);
/* 7ae8:01af: Gives the item of a command another text. */
void w2c_setMenuItemText(int16_t command, int32_t text, const uint8_t *bar, const uint8_t *commands,
    const uint8_t *menus, uint8_t *segment);

/* A menu row: its items, caption, number, places, which items can be chosen and which have a tick. */
enum { MENU_BYTES = 46, MENU_TITLE = 4, MENU_ID = 8, MENU_X = 0xe, MENU_LEFT = 0x16, MENU_TOP = 0x18, MENU_ENABLED = 0x1a,
    MENU_SHOWN = 0x1e, MENU_CHECKED = 0x20, MENU_WIDTH = 0x24, MENU_HEIGHT = 0x26, MENU_KEY_X = 0x28,
    BAR_MENUS = 8, BAR_COMMANDS = 10, COMMAND_BYTES = 8 };
/* state: the menu that is open and the item under the mouse, after the two the light is on. */
enum { STATE_LIT = 0, STATE_LIT_TITLE = 2, STATE_MENU = 6, STATE_ITEM = 8, STATE_FIRST_ID = 10, STATE_READY = 12 };
enum { MENU_NONE = 0xff };

#endif
