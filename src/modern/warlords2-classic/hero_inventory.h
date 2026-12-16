#ifndef WARLORDS2_CLASSIC_HERO_INVENTORY_H
#define WARLORDS2_CLASSIC_HERO_INVENTORY_H

#include "turn.h"

void w2c_pickUpHeroItem(W2cTurn *turn, const W2cSelectedArmy *holder, int item);
int w2c_takeHeroItem(W2cTurn *turn, int hero, int item);
int w2c_dropHeroItem(W2cTurn *turn, int hero, int item);
int w2c_plantStandard(W2cTurn *turn, int hero);
int w2c_heroBattleItems(W2cTurn *turn, int hero);
int w2c_heroCommandItems(W2cTurn *turn, int hero);
void w2c_listHeroInventory(W2cTurn *turn, int mode, W2cPoint at, const W2cSelectedArmy *army);
/* Mode 2 (carried) or, with include_ground, 6 (carried then on the hero's tile) for army index hero. */
void w2c_listHeroItems(W2cTurn *turn, int hero, int include_ground);

#endif
