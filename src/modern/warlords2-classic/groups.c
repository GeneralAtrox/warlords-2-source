#include "groups.h"
#include "search.h"
#include <string.h>

/* 1.02 1b62:0024: the offset of an owner's row in the scenario's unit-strength table (29 bytes a row from
   3c04:0x60b); the neutral owner 15 has row 8, at 0x6f3. */
int w2c_armyTypeRecordOffset(int type)
{
    return (int16_t)type == 15 ? 0x6f3 : (int16_t)((int16_t)type * 0x1d + 0x60b);
}

static const int8_t *rank_row(const W2cArmyWorld *world, int owner)
{
    return world->strength + (int16_t)(w2c_armyTypeRecordOffset(owner) - 0x60b);
}

static int grade(const W2cArmyWorld *world, int side, const W2cSelectedArmy *army)
{
    return rank_row(world, side)[army->type];
}

/* Whether list[i] goes above list[i - 1]: a higher group byte, or the same group and a higher rank in the row; with
   prefer_marked, also a marked army of a lower group. */
static int moves_up(W2cSelectedArmy *const *list, const int *marked, int prefer_marked, const int8_t *row, int i)
{
    const W2cSelectedArmy *cur = list[i], *prev = list[i - 1];
    if (cur->reserved < prev->reserved && marked[i] && prefer_marked)
        return 1;
    if (cur->reserved != prev->reserved)
        return cur->reserved > prev->reserved;
    return row[(int8_t)cur->type] > row[(int8_t)prev->type];
}

/* 1.02 1b62:0a03: an insertion sort of count army pointers by rank (moves_up). A position is marked when its army
   is one of the selected armies (only with two or more selected) or the selection's leader; the marks stay with
   the positions. The rank row is the first army's owner's. */
void w2c_sortArmyPointersByRank(W2cTurn *turn, W2cSelectedArmy **list, int count, int prefer_marked)
{
    const W2cArmyWorld *world = turn->world;
    const W2cSelection *s = world->selection;
    const int8_t *row = world->strength;
    int marked[8]; /* position 0 is never moved up, so it has no mark */
    for (int i = 1; i < count; ++i) {
        marked[i] = 0;
        for (int j = 0; j < world->group_count && s->multiple; ++j)
            if (list[i] == s->armies[j]) {
                marked[i] = 1;
                break;
            }
        if (list[i] == s->leader)
            marked[i] = 1;
    }
    if (count > 0)
        row = rank_row(world, (int8_t)list[0]->owner);
    for (int i = 1; i < count; ++i)
        for (int j = i; j > 0 && moves_up(list, marked, prefer_marked, row, j); --j) {
            W2cSelectedArmy *kept = list[j];
            list[j] = list[j - 1];
            list[j - 1] = kept;
        }
}

/* 1.02 1b62:09ce: with two or more armies selected, the selection sorted by rank, nothing preferred. */
void w2c_sortCurrentStackByRank(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    if (world->selection->multiple)
        w2c_sortArmyPointersByRank(turn, world->selection->armies, world->group_count, 0);
}

/* 1.02 1b62:09ec: the first count armies on the tile (world->tile_armies) sorted by rank. */
void w2c_sortStackArmyListByRank(W2cTurn *turn, int count, int prefer_marked)
{
    w2c_sortArmyPointersByRank(turn, turn->world->tile_armies, count, prefer_marked);
}

void w2c_arrangeGroupPortraits(W2cTurn *turn, W2cGroupPanel *panel, int sort)
{
    int side = turn->world->selection->movement->search->current_side;
    if (sort) {
        for (int i = 1; i < panel->count; ++i) {
            W2cSelectedArmy *a = panel->army[i];
            int16_t group = panel->group[i], selected = panel->selected[i];
            int j = i;
            while (j && (group < panel->group[j - 1] ||
                         (group == panel->group[j - 1] &&
                          grade(turn->world, side, a) > grade(turn->world, side, panel->army[j - 1])))) {
                panel->army[j] = panel->army[j - 1];
                panel->group[j] = panel->group[j - 1];
                panel->selected[j] = panel->selected[j - 1];
                --j;
            }
            panel->army[j] = a;
            panel->group[j] = group;
            panel->selected[j] = selected;
        }
    }
    panel->border[0] = 0;
    for (int i = 1; i < panel->count; ++i)
        panel->border[i] = panel->group[i] == panel->group[i - 1] ? -1 : 0;
    int first = 0;
    while (first < panel->count && !panel->selected[first])
        ++first;
    panel->first_selected = -1;
    if (first == panel->count)
        return;
    for (int i = 0; i < panel->count; ++i)
        if (!!panel->selected[i] != (panel->group[i] == panel->group[first]))
            return;
    panel->first_selected = (int16_t)first;
    panel->border[first] = 1;
}

void w2c_openGroupPanel(W2cTurn *turn, W2cGroupPanel *panel)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *selection = world->selection;
    memset(panel, 0, sizeof(*panel));
    panel->allocator_slot_one = 1;
    panel->first_selected = -1;
    if (!selection->leader)
        return;
    if (!selection->multiple) {
        world->group_count = 1;
        selection->armies[0] = selection->leader;
    }
    w2c_armiesAtTile(world, selection->leader->position, &panel->count);
    w2c_sortStackArmyListByRank(turn, panel->count, 0);
    int group = -1, previous = -1;
    for (int i = 0; i < 8; ++i) {
        if (i >= panel->count) {
            panel->group[i] = panel->border[i] = -1;
            continue;
        }
        W2cSelectedArmy *a = world->tile_armies[i];
        panel->army[i] = a;
        if (!a->reserved || a->reserved != previous)
            ++group;
        previous = a->reserved;
        panel->group[i] = (int16_t)group;
        for (int j = 0; j < world->group_count; ++j)
            if (selection->armies[j] == a)
                panel->selected[i] = 1;
    }
    w2c_arrangeGroupPortraits(turn, panel, 0);
}

int16_t w2c_freeArmyGroupId(const W2cTurn *turn, int16_t original_slot_one)
{
    /* DOS initializes entries 2..254. Word 1 is inherited stack data until
       an army using the defend group marks it. */
    uint8_t used[256] = {0};
    used[1] = original_slot_one != 0;
    int side = turn->world->selection->movement->search->current_side;
    for (int i = turn->world->army_count; i-- > 0;) {
        const W2cSelectedArmy *a = &turn->world->armies[i];
        if (a->owner == side && a->position.x >= 0)
            used[a->reserved] = 1;
    }
    for (int id = 1; id < 255; ++id)
        if (!used[id])
            return (int16_t)id;
    return 0;
}

static void w2c_applyGroupPortraits(W2cTurn *turn, W2cGroupPanel *panel)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *selection = world->selection;
    uint8_t reusable[8];
    int remaining = 0;
    memset(selection->armies, 0, sizeof(selection->armies));
    world->group_count = 0;
    for (int i = 0; i < panel->count; ++i) {
        W2cSelectedArmy *a = panel->army[i];
        if (panel->selected[i]) {
            selection->armies[world->group_count++] = a;
            a->flags |= 1;
        }
        if (a->reserved > 1) {
            int j = 0;
            while (j < remaining && reusable[j] != a->reserved)
                ++j;
            if (j == remaining)
                reusable[remaining++] = a->reserved;
        }
    }
    selection->leader = selection->armies[0];
    selection->multiple = world->group_count > 1;
    for (int i = 1; i < world->group_count; ++i)
        selection->armies[i]->destination = selection->leader->destination;
    for (int first = 0; first < panel->count;) {
        int end = first + 1;
        while (end < panel->count && panel->group[end] == panel->group[first])
            ++end;
        uint8_t id = 0;
        if (end - first > 1) {
            if (!(panel->army[first]->flags & 1))
                id = 1;
            else if (--remaining > 0)
                id = reusable[remaining];
            else
                id = (uint8_t)w2c_freeArmyGroupId(turn, panel->allocator_slot_one);
        }
        for (int i = first; i < end; ++i)
            panel->army[i]->reserved = id;
        first = end;
    }
    if (selection->leader)
        w2c_stackMovementMode(turn);
}

static void finish_group_order(W2cTurn *turn, W2cGroupPanel *panel, int sort)
{
    w2c_arrangeGroupPortraits(turn, panel, sort);
    w2c_applyGroupPortraits(turn, panel);
    if (turn->world->selection->leader) {
        int16_t count;
        w2c_armiesAtTile(turn->world, turn->world->selection->leader->position, &count);
        w2c_sortStackArmyListByRank(turn, count, 0);
    }
}

void w2c_joinTileGroups(W2cTurn *turn, W2cGroupPanel *panel)
{
    if (!turn->world->selection->leader)
        return;
    for (int i = 0; i < panel->count; ++i) {
        panel->group[i] = 0;
        panel->selected[i] = 1;
    }
    finish_group_order(turn, panel, 1);
}

void w2c_splitTileGroups(W2cTurn *turn, W2cGroupPanel *panel)
{
    if (!panel->count)
        return;
    for (int i = 0; i < panel->count; ++i) {
        panel->group[i] = (int16_t)i;
        panel->selected[i] = i == 0;
    }
    finish_group_order(turn, panel, 1);
}

void w2c_selectGroupPortrait(W2cTurn *turn, W2cGroupPanel *panel, int slot)
{
    if (slot < 0 || slot >= panel->count)
        return;
    int group = panel->group[slot];
    for (int i = 0; i < panel->count; ++i)
        panel->selected[i] = panel->group[i] == group;
    finish_group_order(turn, panel, 0);
}

void w2c_toggleGroupArmy(W2cTurn *turn, W2cGroupPanel *panel, int slot)
{
    if (slot < 0 || slot >= panel->count)
        return;
    if (!panel->selected[slot]) {
        int first = 0;
        while (first < panel->count && !panel->selected[first])
            ++first;
        if (first == panel->count)
            return;
        panel->group[slot] = panel->group[first];
        panel->selected[slot] = 1;
    } else {
        uint8_t counts[8] = {0};
        for (int i = 0; i < panel->count; ++i)
            ++counts[panel->group[i]];
        if (counts[panel->group[slot]] > 1) {
            int empty = 0;
            while (counts[empty])
                ++empty;
            panel->group[slot] = (int16_t)empty;
            panel->selected[slot] = 0;
        }
    }
    finish_group_order(turn, panel, 1);
}
