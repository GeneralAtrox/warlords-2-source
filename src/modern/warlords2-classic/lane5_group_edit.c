#include "lane5_calls.h"
#include "groups.h"
#include "search.h"
#include <stddef.h>

/* groups.c applies edits immediately. The modal dialog has a Cancel button,
 * so use a detached panel and discard the turn changes. Each temporary army
 * identifies its old slot even after the live routine has sorted the panel.
 * The dialog's own arrange call then sorts using the real army ranks. */
typedef struct {
    W2cGroupPanel panel;
    W2cSelectedArmy army[8];
    W2cTurn turn;
    W2cArmyWorld world;
    W2cSelection selection;
    W2cMovement movement;
    W2cSearch rules;
} GroupEdit;

static void begin_edit(GroupEdit *edit, const uint8_t *group, const uint8_t *selected, int16_t count)
{
    static const uint8_t traits[6] = {0};
    static const int8_t rank[29] = {0};
    edit->turn.world = &edit->world;
    edit->turn.unit_traits = traits;
    edit->turn.levels[0] = 1;
    edit->world.selection = &edit->selection;
    edit->world.armies = edit->army;
    edit->world.army_count = count;
    edit->world.strength = rank;
    edit->selection.movement = &edit->movement;
    edit->selection.leader = edit->army;
    edit->movement.search = &edit->rules;
    edit->panel.count = count;
    for (int i = 0; i < count; ++i) {
        edit->panel.army[i] = &edit->army[i];
        edit->panel.group[i] = l4_word(group, 2 * i);
        edit->panel.selected[i] = l4_word(selected, 2 * i);
    }
}

static void finish_edit(const GroupEdit *edit, uint8_t *group, uint8_t *selected)
{
    for (int i = 0; i < edit->panel.count; ++i) {
        int slot = (int)(edit->panel.army[i] - edit->army);
        l4_put(group, 2 * slot, edit->panel.group[i]);
        l4_put(selected, 2 * slot, edit->panel.selected[i]);
    }
}

/* 89e0:157d */
void w2c_toggleStackDialogArmy(int16_t slot, const uint8_t *count, uint8_t *group, uint8_t *selected)
{
    GroupEdit edit = {0};
    begin_edit(&edit, group, selected, l4_word(count, 0));
    w2c_toggleGroupArmy(&edit.turn, &edit.panel, slot);
    finish_edit(&edit, group, selected);
    W2C_CALL(w2c_l5Arrange)(1);
    W2C_CALL(w2c_l5DrawStack)(0, 0, 0);
    W2C_CALL(w2c_l5GroupLooks)();
}

/* 89e0:166f */
void w2c_selectStackDialogSubgroup(int16_t slot, const uint8_t *count, uint8_t *group,
    uint8_t *selected)
{
    GroupEdit edit = {0};
    begin_edit(&edit, group, selected, l4_word(count, 0));
    w2c_selectGroupPortrait(&edit.turn, &edit.panel, slot);
    finish_edit(&edit, group, selected);
    W2C_CALL(w2c_l5Arrange)(0);
    W2C_CALL(w2c_l5DrawStack)(0, 0, -1);
    W2C_CALL(w2c_l5GroupLooks)();
}

/* 89e0:16c5 */
void w2c_groupAllStackDialogArmies(const uint8_t *count, uint8_t *group, uint8_t *selected)
{
    GroupEdit edit = {0};
    begin_edit(&edit, group, selected, l4_word(count, 0));
    w2c_joinTileGroups(&edit.turn, &edit.panel);
    finish_edit(&edit, group, selected);
    W2C_CALL(w2c_l5Arrange)(1);
    W2C_CALL(w2c_l5DrawStack)(0, 0, -1);
    W2C_CALL(w2c_l5GroupLooks)();
}

/* 89e0:1704 */
void w2c_ungroupAllStackDialogArmies(const uint8_t *count, uint8_t *group, uint8_t *selected)
{
    GroupEdit edit = {0};
    begin_edit(&edit, group, selected, l4_word(count, 0));
    w2c_splitTileGroups(&edit.turn, &edit.panel);
    finish_edit(&edit, group, selected);
    W2C_CALL(w2c_l5Arrange)(1);
    W2C_CALL(w2c_l5DrawStack)(0, 0, -1);
    W2C_CALL(w2c_l5GroupLooks)();
}
