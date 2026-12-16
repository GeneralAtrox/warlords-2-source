#include "groups.h"
#include "search.h"
#include <string.h>

static int grade(const W2cArmyWorld *world, int side, const W2cSelectedArmy *army)
{
    return world->strength[29 * side + army->type];
}

static void sort_tile_portraits(W2cTurn *turn, int count)
{
    W2cArmyWorld *world = turn->world;
    if (!count)
        return;
    int side = world->tile_armies[0]->owner;
    if (side == 15)
        side = 8;
    for (int i = 1; i < count; ++i) {
        W2cSelectedArmy *a = world->tile_armies[i];
        int j = i;
        while (j) {
            W2cSelectedArmy *previous = world->tile_armies[j - 1];
            if (previous->reserved > a->reserved ||
                (previous->reserved == a->reserved &&
                 grade(world, side, previous) >= grade(world, side, a)))
                break;
            world->tile_armies[j] = previous;
            --j;
        }
        world->tile_armies[j] = a;
    }
}

void w2c_arrangeGroupPortraits(W2cTurn *turn, W2cGroupPanel *panel, int sort)
{
    int side = turn->world->selection->movement->search->current_side;
    if (side == 15)
        side = 8;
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
    sort_tile_portraits(turn, panel->count);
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
        sort_tile_portraits(turn, count);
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
