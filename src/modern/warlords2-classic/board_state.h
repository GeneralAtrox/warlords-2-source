#ifndef W2C_BOARD_STATE_H
#define W2C_BOARD_STATE_H

/* W2START's board window: its state, command ids and the menus and status
 * line board_menus.c keeps (split from board_window.c). */
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "board_window.h"
#include "board_graphics.h"

enum { SIZE_PX = W2C_VIEW_SIZE * W2C_TILE_PIXELS };
typedef struct {
    W2cTurn *turn;
    W2cBoardGraphics graphics;
    W2cPoint center;
    char last_action[112];
    HWND status;
    HMENU city_menu, hero_menu, group_menu;
    const W2cBoardNames *names;
    int city, choosing_delivery;
    int16_t city_choice;
    BITMAPINFO bitmap;
    uint32_t pixels[SIZE_PX * SIZE_PX], colors[16];
} Board;

enum { NEXT = 1, MOVE, ALL, DEFEND, END_TURN, OCCUPY, PILLAGE, SACK, RAZE, SLOT1, SLOT4 = SLOT1 + 3, STOP, DELIVERY, LOCAL };
enum { BLESS = LOCAL + 1, REQUEST_QUEST, QUEST_REPORT, JOIN_GROUPS, SPLIT_GROUPS, SELECT_GROUP,
       TOGGLE_ARMY = SELECT_GROUP + 8, GROUP_END = TOGGLE_ARMY + 8, SEARCH_RUIN = GROUP_END + 1 };
enum { HERO_COMMAND = 100, TAKE_ITEM = 22, PLANT_STANDARD = 2 * TAKE_ITEM, HERO_ACTIONS = PLANT_STANDARD + 1 };

int w2c_boardClamp(int position, int low, int high);
void w2c_boardRedraw(HWND window, Board *board);
void w2c_boardReportQuest(Board *board);
void w2c_boardGroupMenu(Board *board);

#endif
