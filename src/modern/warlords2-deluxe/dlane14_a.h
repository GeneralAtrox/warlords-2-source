#ifndef WARLORDS2_DELUXE_DLANE14_A_H
#define WARLORDS2_DELUXE_DLANE14_A_H

#include <stdint.h>

#include "dlane14_a_calls.h"
#include "orders.h"
#include "production.h"

/* Lane 14 group a: the army record and selection routines of DOS 2.2.4 segment 76ab that no live function performs.
   The game functions take the live army types; the *Blocks adapters only marshal the DOS globals
   (research/check-specs-deluxe-lane14a.tsv). */

/* dlane14_a_army.c */
void w2d_addArmyStrength(W2DArmy *army, int16_t amount);
const int8_t *w2d_getDispPri(const int8_t *priorities, int16_t side);
int16_t w2d_armyNumber(const W2DArmy *armies, int16_t count, const W2DArmy *army);
W2DArmy *w2d_findArmyOrClearTile(W2DArmy *armies, int16_t count, uint8_t *tiles, const W2DPoint *at);
void w2d_announceNewArmy(const W2DArmy *armies, const W2DArmy *army);
void w2d_storeArmyRecord(W2DArmy *armies, int16_t index, const W2DArmy *record);
W2DArmy *w2d_msgAddArmy(W2DProduction *p);
uint8_t w2d_stackHasArmyType(const W2DArmy *armies, int16_t count, int16_t x, int16_t y, int16_t type);
int16_t w2d_armyOwner(const W2DArmy *army);
uint8_t w2d_squareCheckDisabled(int16_t x, int16_t y);

/* dlane14_a_sort.c */
void w2d_sortArmyIndicesByType(int16_t *indices, const W2DArmy *armies);
void w2d_sortGroup(const W2DArmyOrders *orders, W2DArmy **group, int16_t count, int16_t moved);
void w2d_sortFindGroup(W2DArmyOrders *orders, int16_t count, int16_t moved);
void w2d_sortCurrentGroup(W2DArmyOrders *orders);

/* dlane14_a_disband.c: previous is the far pointer at ds:0x8048, quest the current side's 12-byte quest record. */
void w2d_doActualDisband(W2DArmyOrders *orders, W2DArmy **previous, uint8_t *quest);
void w2d_doDisband(W2DArmyOrders *orders, W2DArmy **previous, uint8_t *quest, const uint8_t *text);

/* dlane14_a_blocks.c: the DOS 2.2.4 global blocks. state is the game-state segment 3ba8, armies the army table
   2dc1:8880, group the eight far pointers at ds:0x8028, find those at ds:0x8008, selected the far pointer ds:0x804c,
   grouped the byte ds:0xebe, group_count the word ds:0x7fe8 and text the disband texts at ds:0xebf. */
uint32_t w2d_getDispPriBlocks(const uint8_t *state, int16_t side);
int16_t w2d_armyNumberBlocks(const uint8_t *state, const uint8_t *armies, const uint8_t *army);
uint32_t w2d_findArmyOrClearTileBlocks(const uint8_t *state, uint8_t *tiles, const uint8_t *at);
void w2d_announceNewArmyBlocks(const uint8_t *armies, const uint8_t *army);
uint32_t w2d_msgAddArmyBlocks(uint8_t *state, uint8_t *armies);
uint8_t w2d_stackHasArmyTypeBlocks(const uint8_t *state, const uint8_t *armies, int16_t x, int16_t y, int16_t type);
void w2d_sortGroupBlocks(int16_t count, uint8_t *list, int16_t moved, const uint8_t *state, uint8_t *armies,
                         const uint8_t *group, const uint8_t *selected, const uint8_t *grouped,
                         const uint8_t *group_count);
void w2d_sortFindGroupBlocks(int16_t count, int16_t moved, const uint8_t *state, uint8_t *armies, uint8_t *find,
                             const uint8_t *group, const uint8_t *selected, const uint8_t *grouped,
                             const uint8_t *group_count);
void w2d_sortCurrentGroupBlocks(const uint8_t *state, uint8_t *armies, uint8_t *group, const uint8_t *selected,
                                const uint8_t *grouped, const uint8_t *group_count);
void w2d_doActualDisbandBlocks(uint8_t *state, uint8_t *armies, const uint8_t *group, uint8_t *selected,
                               uint8_t *previous, uint8_t *grouped);
void w2d_doDisbandBlocks(uint8_t *state, uint8_t *armies, const uint8_t *group, uint8_t *selected,
                         uint8_t *previous, uint8_t *grouped, const uint8_t *group_count, const uint8_t *text);

#endif
