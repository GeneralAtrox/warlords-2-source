#ifndef WARLORDS2_CLASSIC_GAME_LOGIC_H
#define WARLORDS2_CLASSIC_GAME_LOGIC_H

#include "army_orders.h"
#include <stdint.h>

/* The game screen's rules for its buttons and menus (WARLORD2.EXE 1.02
 * overlay 8065), shared by WAR2 and the comparison library. Buttons are
 * reached through W2cButtonOps: the original's 18a9:066e (a look, drawn
 * when it changes), 18a9:03b3 (hidden) and 18a9:05f0 (a look, always
 * drawn). Menus through W2cMenuOps: 2372:0eab (a whole menu) and 2372:0ef8
 * (one command). */

typedef struct {
    void *context;
    void (*look)(void *context, int id, int look);
    void (*hide)(void *context, int id);
    void (*redraw)(void *context, int id, int look);
} W2cButtonOps;

typedef struct {
    void *context;
    void (*menu)(void *context, int menu, int on);
    void (*command)(void *context, int command, int on);
} W2cMenuOps;

/* What 8065:0174 reads. */
typedef struct {
    int selected;                       /* DS 451b:1f02, the selected army, is set */
    int16_t moves_total, moves_shown;   /* DS 2ea6 and 2ea8 */
    int army_in_reach;                  /* 8c07:09e7 */
    int destination_set;                /* the selected army's destination x and y are >= 0 */
    int all_selected;                   /* 89e0:0567 */
    int16_t stack_count;                /* DS 30f6, the armies in the stack panel */
    int16_t diplomacy;                  /* 3c04:0x11c */
    uint8_t stance;                     /* 3c04:0x153b + side * 9 */
} W2cGameButtons;

/* What 8065:0519 reads. */
typedef struct {
    int saved_games, saved_maps, selected, has_hero, plant_flag, search;
    int16_t random_map, started;        /* 3c04:0x120, 0x130 */
    int16_t terrain_class;              /* class (3c04:0x710) of the selected army's tile */
    int16_t cities_owned;               /* DS 5dea[side] */
    int16_t diplomacy, turn, turn_locked; /* 3c04:0x11c, game_turn(), 3c04:0x15b */
} W2cGameMenus;

/* 8065:0418: the order buttons greyed while the first turn starts. */
void w2c_gameButtonsOff(const W2cButtonOps *ops);
/* 8065:0174 up to its calls of 8065:0519 and 545c:00aa. */
void w2c_gameButtonLooks(const W2cGameButtons *b, const W2cButtonOps *ops);
/* 8065:0519. */
void w2c_gameMenuEnables(const W2cGameMenus *m, const W2cMenuOps *ops);
/* 89e0:0567: 0 with no army selected, 1 for a stack of one, else 1 when
 * every flag of the stack panel (DS 6842) is set. */
int16_t w2c_stackAllSelected(int selected, int16_t count, const int16_t *included);
/* 8c07:09e7: 1 when side has an army with x >= 0, flag 1 set and flag 0x40
 * clear within 10000 (16-bit manhattan distance, 0 counted as 9000) of
 * point. The original keeps the nearest one in locals it never returns. */
int16_t w2c_armyInReach(const W2cSelectedArmy *armies, int16_t count, uint8_t side, W2cPoint point);

#endif
