#include <stdio.h>
#include <string.h>

#include "dlane24_stack.h"

/* Changing the selected group from the panel in Deluxe 2.2.4 (segment aeed). An army of the stack outside the
   selected group is added by a click on it, one inside leaves for a group of its own; a bracket selects that whole
   group; the button joins all or splits all. The stack dialog (dlane24_stack.c) edits the same way. */

enum { MISSION_ALONE = 0, MISSION_DEFEND = 1 };
enum { RUN_ONE_SELECTED = 0, RUN_SELECTED = 1, RUN_ONE = 2, RUN_OTHER = 3 };

static int16_t group_of(const uint8_t *stack, int16_t place)
{
    return l24_rd16(stack, L24_GROUP + 2 * place);
}

/* Moves an army in or out of the selected group. */
static void toggle_army(uint8_t *stack, int16_t count, int16_t place)
{
    int16_t group = place;
    uint8_t used[L24_PLACES] = { 0 };
    if (stack[L24_MARK + place] == 0) {
        for (int16_t i = 0; i < count; ++i) {
            if (stack[L24_MARK + i]) {
                group = group_of(stack, i);
                break;
            }
        }
        stack[L24_MARK + place] = 1;
        l24_wr16(stack, L24_GROUP + 2 * place, group);
        return;
    }
    for (int16_t i = 0; i < count; ++i)
        ++used[group_of(stack, i)];
    if (used[group_of(stack, place)] == 1)
        return;
    for (group = 0; group < L24_PLACES && used[group]; ++group)
        ;
    stack[L24_MARK + place] = 0;
    l24_wr16(stack, L24_GROUP + 2 * place, group);
}

/* Selects all armies of one army's group. */
static void select_group(uint8_t *stack, int16_t count, int16_t place)
{
    const int16_t group = group_of(stack, place);
    for (int16_t i = 0; i < count; ++i)
        stack[L24_MARK + i] = group_of(stack, i) == group;
}

static void join_all(uint8_t *stack, int16_t count)
{
    for (int16_t i = 0; i < count; ++i) {
        l24_wr16(stack, L24_GROUP + 2 * i, 0);
        stack[L24_MARK + i] = 1;
    }
}

/* Every army alone, the first selected. */
static void split_all(uint8_t *stack, int16_t count)
{
    for (int16_t i = 0; i < count; ++i) {
        l24_wr16(stack, L24_GROUP + 2 * i, i);
        stack[L24_MARK + i] = 0;
    }
    stack[L24_MARK] = 1;
}

static void apply_edit(int16_t sort)
{
    W2D_CALL(w2d_l24_arrange)(sort);
    W2D_CALL(w2d_l24_applyPortraits)(0);
    W2D_CALL(w2d_l24_drawPanel)();
    W2D_CALL(w2d_l24_notifyView)();
}

static void show_edit(int16_t sort, int16_t place)
{
    W2D_CALL(w2d_l24_arrange)(sort);
    W2D_CALL(w2d_l24_drawStackDialog)(0, 0, place);
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 aeed:0def */
void w2d_selectGroupPortrait(int16_t place, uint8_t *stack, const int16_t *count)
{
    select_group(stack, *count, place);
    apply_edit(0);
}

/* 2.2.4 aeed:0e40 */
void w2d_toggleGroupArmy(int16_t place, uint8_t *stack, const int16_t *count)
{
    toggle_army(stack, *count, place);
    apply_edit(1);
}

/* 2.2.4 aeed:0f27 */
void w2d_joinTileGroups(const uint32_t *selected, uint8_t *stack, const int16_t *count)
{
    if (*selected == 0)
        return;
    join_all(stack, *count);
    apply_edit(1);
}

/* 2.2.4 aeed:0f6c */
void w2d_splitTileGroups(uint8_t *stack, const int16_t *count)
{
    split_all(stack, *count);
    apply_edit(1);
}

/* 2.2.4 aeed:19c0 */
void w2d_toggleStackDialogArmy(int16_t place, uint8_t *stack, const int16_t *count)
{
    toggle_army(stack, *count, place);
    show_edit(1, 0);
}

/* 2.2.4 aeed:1aa9 */
void w2d_selectStackDialogSubgroup(int16_t place, uint8_t *stack, const int16_t *count)
{
    select_group(stack, *count, place);
    show_edit(0, -1);
}

/* 2.2.4 aeed:1afb */
void w2d_groupAllStackDialogArmies(uint8_t *stack, const int16_t *count)
{
    join_all(stack, *count);
    show_edit(1, -1);
}

/* 2.2.4 aeed:1b36 */
void w2d_ungroupAllStackDialogArmies(uint8_t *stack, const int16_t *count)
{
    split_all(stack, *count);
    show_edit(1, -1);
}

static void swap_places(uint8_t *stack, int16_t place)
{
    const uint32_t army = l24_rd32(stack, L24_ARMY + 4 * place);
    const int16_t group = group_of(stack, place);
    const uint8_t mark = stack[L24_MARK + place];
    l24_wr32(stack, L24_ARMY + 4 * place, l24_rd32(stack, L24_ARMY + 4 * place - 4));
    l24_wr32(stack, L24_ARMY + 4 * place - 4, army);
    l24_wr16(stack, L24_GROUP + 2 * place, group_of(stack, (int16_t)(place - 1)));
    l24_wr16(stack, L24_GROUP + 2 * place - 2, group);
    stack[L24_MARK + place] = stack[L24_MARK + place - 1];
    stack[L24_MARK + place - 1] = mark;
}

/* Whether an army belongs before the one at the place above: by group number, then by the side's display order. */
static uint8_t goes_before(const uint8_t *stack, const uint8_t *armies, const uint8_t *rank, int16_t place)
{
    const int16_t group = group_of(stack, place), above = group_of(stack, (int16_t)(place - 1));
    if (group != above)
        return group < above;
    return (int8_t)rank[(int8_t)l24_place(armies, stack, place)[L24_ARMY_TYPE]]
        > (int8_t)rank[(int8_t)l24_place(armies, stack, (int16_t)(place - 1))[L24_ARMY_TYPE]];
}

/* 2.2.4 aeed:1da2: puts the stack in order (when sort is set), starts a bracket at each group's first army, and
   lights the bracket of the first selected one when the marks are exactly one group (else no top: -1). */
void w2d_arrangeGroupPortraits(int16_t sort, uint8_t *stack, const int16_t *count, const uint8_t *game,
    const uint8_t *armies)
{
    const uint8_t *rank = game + (uint16_t)W2D_CALL(w2d_l24_displayOrder)(l24_rd16(game, L24_SIDE));
    if (sort) {
        for (int16_t i = 1; i < *count; ++i) {
            for (int16_t place = i; place > 0 && goes_before(stack, armies, rank, place); --place)
                swap_places(stack, place);
        }
    }
    l24_wr16(stack, L24_BRACKET, L24_BRACKET_OFF);
    for (int16_t i = 1; i < *count; ++i)
        l24_wr16(stack, L24_BRACKET + 2 * i,
            group_of(stack, i) == group_of(stack, (int16_t)(i - 1)) ? L24_BRACKET_NONE : L24_BRACKET_OFF);
    int16_t top = 0;
    while (top < *count && stack[L24_MARK + top] == 0)
        ++top;
    uint8_t whole = top < *count;
    for (int16_t i = 0; whole && i < *count; ++i)
        whole = (stack[L24_MARK + i] != 0) == (group_of(stack, i) == group_of(stack, top));
    l24_wr16(stack, L24_TOP, whole ? top : -1);
    if (whole)
        l24_wr16(stack, L24_BRACKET + 2 * top, L24_BRACKET_ON);
}

/* 2.2.4 aeed:11e9: fills the stack from the armies on the selected group's square; a group there is a run of armies
   with the same mission number. */
void w2d_openGroupPanel(const uint8_t *several, int16_t *group_size, uint32_t *group, const uint32_t *selected,
    const uint32_t *found, uint8_t *stack, int16_t *count, const uint8_t *armies)
{
    int16_t number, run = -1, last = -1;
    if (*several == 0) {
        *group_size = 1;
        group[0] = *selected;
    }
    const uint8_t *leader = l24_army(armies, *selected);
    W2D_CALL(w2d_l24_collectArmies)(l24_rd16(leader, 0), l24_rd16(leader, 2), &number);
    W2D_CALL(w2d_l24_sortGroup)(number, 0);
    for (int16_t i = 0; i < number; ++i) {
        uint8_t mark = 0;
        for (int16_t k = 0; k < *group_size && !mark; ++k)
            mark = group[k] == found[i];
        const int16_t mission = l24_army(armies, found[i])[L24_ARMY_MISSION];
        const uint8_t starts = mission != last || mission == MISSION_ALONE || run < 0;
        run = (int16_t)(run + starts);
        l24_wr16(stack, L24_BRACKET + 2 * i, starts ? L24_BRACKET_OFF : L24_BRACKET_NONE);
        l24_wr16(stack, L24_GROUP + 2 * i, run);
        l24_wr32(stack, L24_ARMY + 4 * i, found[i]);
        stack[L24_MARK + i] = mark;
        last = mission;
    }
    for (int16_t i = number; i < L24_PLACES; ++i) {
        stack[L24_MARK + i] = 0;
        l24_wr16(stack, L24_GROUP + 2 * i, -1);
        l24_wr16(stack, L24_BRACKET + 2 * i, L24_BRACKET_NONE);
        l24_wr32(stack, L24_ARMY + 4 * i, 0);
    }
    *count = number;
    W2D_CALL(w2d_l24_arrange)(0);
}

/* The different mission numbers of the stack's armies, without the two fixed ones. */
static int16_t list_missions(const uint8_t *stack, int16_t count, const uint8_t *armies, int16_t *missions)
{
    int16_t number = 0;
    for (int16_t i = 0; i < count; ++i) {
        const int16_t mission = l24_place(armies, stack, i)[L24_ARMY_MISSION];
        int16_t k = 0;
        if (mission == MISSION_ALONE || mission == MISSION_DEFEND)
            continue;
        while (k < number && missions[k] != mission)
            ++k;
        if (k == number)
            missions[number++] = mission;
    }
    return number;
}

/* 2.2.4 aeed:000a: makes the marked armies the selected group and gives each group of the stack a mission number:
   none for a single army, 1 for the armies left behind together, else one of the numbers already here or a new one.
   Then the group is told where its first army was going, and the map is redrawn (all of it when asked, or when the
   order or the view changed). */
void w2d_applyGroupPortraits(int16_t redraw, uint32_t *selected, int16_t *group_size, uint32_t *group,
    uint8_t *several, const uint8_t *stack, const int16_t *count, const int16_t *view, uint8_t *armies)
{
    int16_t missions[L24_PLACES], size[L24_PLACES], kind[L24_PLACES];
    int16_t marked = 0, runs = -1, next = 0;
    const uint8_t *old = l24_army(armies, *selected);
    const int16_t old_x = l24_rd16(old, L24_ARMY_ORDER_X), old_y = l24_rd16(old, L24_ARMY_ORDER_Y), old_view = *view;
    *selected = 0;
    memset(group, 0, L24_PLACES * sizeof *group);
    for (int16_t i = 0; i < *count; ++i) {
        if (stack[L24_MARK + i] == 0)
            continue;
        const uint32_t army = l24_rd32(stack, L24_ARMY + 4 * i);
        uint8_t *flags = l24_army(armies, army) + L24_ARMY_FLAGS;
        if (*selected == 0)
            *selected = army;
        group[marked++] = army;
        l24_wr16(flags, 0, (int16_t)(l24_rd16(flags, 0) | L24_FLAG_SELECTED));
    }
    *group_size = marked;
    *several = marked > 1;
    uint8_t *leader = l24_army(armies, *selected);
    for (int16_t i = 1; i < *group_size; ++i) {
        uint8_t *army = l24_army(armies, group[i]);
        l24_wr16(army, L24_ARMY_ORDER_X, l24_rd16(leader, L24_ARMY_ORDER_X));
        l24_wr16(army, L24_ARMY_ORDER_Y, l24_rd16(leader, L24_ARMY_ORDER_Y));
    }
    W2D_CALL(w2d_l24_applyGroups)(marked, *selected, L24_DATA(0x8028));
    int16_t left = list_missions(stack, *count, armies, missions);
    for (int16_t i = 0; i < *count; ++i) {
        if (i == 0 || group_of(stack, i) != group_of(stack, (int16_t)(i - 1))) {
            size[++runs] = 0;
            kind[runs] = (int16_t)(l24_rd16(l24_place(armies, stack, i), L24_ARMY_FLAGS) & L24_FLAG_SELECTED);
        }
        ++size[runs];
    }
    ++runs;
    for (int16_t run = 0; run < runs; ++run) {
        if (size[run] == 1)
            kind[run] = kind[run] ? RUN_ONE_SELECTED : RUN_ONE;
        else
            kind[run] = kind[run] ? RUN_SELECTED : RUN_OTHER;
    }
    for (int16_t run = 0; run < runs; ++run) {
        int16_t mission;
        if (kind[run] == RUN_ONE || kind[run] == RUN_ONE_SELECTED)
            mission = MISSION_ALONE;
        else if (kind[run] == RUN_OTHER)
            mission = MISSION_DEFEND;
        else
            mission = --left > 0 ? missions[left] : W2D_CALL(w2d_l24_nextMission)();
        for (int16_t end = (int16_t)(next + size[run]); next < end; ++next) {
            uint8_t *army = l24_place(armies, stack, next);
            army[L24_ARMY_MISSION] = (uint8_t)mission;
            W2D_CALL(w2d_l24_updateArmy)(army);
        }
    }
    const int16_t x = l24_rd16(leader, L24_ARMY_ORDER_X), y = l24_rd16(leader, L24_ARMY_ORDER_Y);
    W2D_CALL(w2d_l24_moveStackTo)(x, y);
    if ((uint8_t)redraw || x != old_x || y != old_y || *view != old_view) {
        W2D_CALL(w2d_l24_redrawMap)();
        return;
    }
    W2D_CALL(w2d_l24_redrawTile)(l24_rd16(leader, 0), l24_rd16(leader, 2));
    if (*group_size > 1)
        W2D_CALL(w2d_l24_groupCursor)(l24_rd16(leader, 0), l24_rd16(leader, 2));
    else
        W2D_CALL(w2d_l24_armyCursor)(l24_rd16(leader, 0), l24_rd16(leader, 2));
}
