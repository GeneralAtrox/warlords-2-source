#ifndef WARLORDS2_CLASSIC_HERO_INVENTORY_H
#define WARLORDS2_CLASSIC_HERO_INVENTORY_H

#include "turn.h"

int w2c_pickUpHeroItem(W2cTurn *turn, int hero, int item);
int w2c_dropHeroItem(W2cTurn *turn, int hero, int item);
int w2c_plantStandard(W2cTurn *turn, int hero);
int w2c_heroBattleItems(W2cTurn *turn, int hero);
int w2c_heroCommandItems(W2cTurn *turn, int hero);
void w2c_listHeroInventory(W2cTurn *turn, int hero, int include_ground);

#endif
