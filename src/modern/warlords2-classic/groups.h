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
/* 1.02 1b62:0024: the offset of an owner's row (15: row 8) in the unit-strength table at 3c04:0x60b. */
int w2c_armyTypeRecordOffset(int type);
/* 1.02 1b62:0a03, 09ce and 09ec: army pointers, the selection and the armies on the tile sorted by rank. */
void w2c_sortArmyPointersByRank(W2cTurn *turn, W2cSelectedArmy **list, int count, int prefer_marked);
void w2c_sortCurrentStackByRank(W2cTurn *turn);
void w2c_sortStackArmyListByRank(W2cTurn *turn, int count, int prefer_marked);
int16_t w2c_freeArmyGroupId(const W2cTurn *turn, int16_t original_slot_one);

#endif
