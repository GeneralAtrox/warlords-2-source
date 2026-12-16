#ifndef WARLORDS2_CLASSIC_GROUPS_H
#define WARLORDS2_CLASSIC_GROUPS_H

#include "turn.h"

typedef struct {
    W2cSelectedArmy *army[8];
    int16_t group[8], selected[8], border[8], count, first_selected;
    /* DOS leaves the word for group ID 1 uninitialized when allocating a
       new group. Interactive play reserves ID 1 for defenders. Replays can
       supply the observed DOS word instead. */
    int16_t allocator_slot_one;
} W2cGroupPanel;

void w2c_openGroupPanel(W2cTurn *turn, W2cGroupPanel *panel);
/* 1.02 89e0:17e7: sorts the rows (sort set), then sets the borders and the first selected row. */
void w2c_arrangeGroupPortraits(W2cTurn *turn, W2cGroupPanel *panel, int sort);
void w2c_joinTileGroups(W2cTurn *turn, W2cGroupPanel *panel);
void w2c_splitTileGroups(W2cTurn *turn, W2cGroupPanel *panel);
void w2c_toggleGroupArmy(W2cTurn *turn, W2cGroupPanel *panel, int slot);
void w2c_selectGroupPortrait(W2cTurn *turn, W2cGroupPanel *panel, int slot);
int16_t w2c_freeArmyGroupId(const W2cTurn *turn, int16_t original_slot_one);

#endif
