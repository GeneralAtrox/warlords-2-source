#ifndef WARLORDS2_CLASSIC_MENU_BAR_H
#define WARLORDS2_CLASSIC_MENU_BAR_H

#include "ui_kit.h"

/* Classic's menu bar (SSG Game Order Report Hero View History Turn) and its
 * drop-down menus: WARLORD2.EXE 7ae8:0052 builds it, 2372 (1.02a 234a)
 * draws and runs it. A menu opens while the mouse button is held on its
 * title and picks the item under the mouse on release, or from the keyboard
 * with its Alt key (F1 or Ins reopens the last one): arrows move, Enter
 * picks, Esc closes. Picking an item yields the key the item stands for
 * (Quit is Ctrl+Q, 17), which the screen then handles like a typed key. */

enum { W2C_MENUS = 8, W2C_MENU_ITEMS = 16, W2C_NO_ITEM = 0xff };

typedef struct {
    const char *text;       /* "%" is a separator line */
    const char *shortcut;   /* right-hand column, or NULL */
    int command, key;
} W2cMenuItem;

typedef struct {
    const char *title;
    int alt_key;            /* BIOS code of its Alt key, e.g. Alt+F 0x121 */
    int count;
    W2cMenuItem items[W2C_MENU_ITEMS];
} W2cMenuDef;

extern const W2cMenuDef w2c_menus[W2C_MENUS];

typedef struct {
    int x, width;           /* title box: x, rounded text width + 8 */
    uint32_t enabled;       /* bit n+1 for the n-th item (separators skipped) */
    int drop_w, drop_h, shortcut_x;
    int item_y[32];         /* top of each item's highlight, 10000 if disabled */
} W2cMenuState;

typedef struct {
    W2cMenuState menus[W2C_MENUS];
    int height;             /* font cell height, 15 */
    int end_x;              /* right edge of the last title box + 8 */
    int open, item;         /* 0x6fa3, 0x6fa5 */
    int last_open, last_item;
    int lit;                /* title shown highlighted, or W2C_NO_ITEM */
    int lit_item;
    double lit_ms;          /* when a shortcut key lit its title */
    uint8_t *saved;         /* the screen under an open drop-down */
} W2cMenuBar;

void w2c_menuBuild(W2cMenuBar *bar, W2cUi *ui);
void w2c_menuFree(W2cMenuBar *bar);
/* 7ae8:02d8: the white bar and the titles, black when a menu has an
 * enabled item and grey (colour 3) otherwise. */
void w2c_menuDrawBar(W2cMenuBar *bar, W2cUi *ui);
/* 2372:0eab with menu -1 for all, and 2372:0ef8 for one command. They
 * change what opens, not the titles already drawn. */
void w2c_menuEnable(W2cMenuBar *bar, int menu, int on);
void w2c_menuEnableCommand(W2cMenuBar *bar, int command, int on);

/* A press in the bar (2372:00f0 mode 1). Returns the picked item's key, 0
 * for none, or -1 when the window closed. */
int w2c_menuMouse(W2cMenuBar *bar, W2cUi *ui);
/* 2372:0047 for a typed key: an Alt key or F1/Ins runs the keyboard menu
 * and the key becomes the picked item's (or 0); a key an item stands for
 * lights its title for a moment and becomes 0 if the item is disabled.
 * Returns -1 when the window closed, else 0. */
int w2c_menuKey(W2cMenuBar *bar, W2cUi *ui, int *key);
/* 2372:11fd, each idle pass: puts out a lit title after 3 BIOS ticks. */
void w2c_menuIdle(W2cMenuBar *bar, W2cUi *ui);

#endif
