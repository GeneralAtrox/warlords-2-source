#include "dlane14_a.h"

enum { GROUP_SIZE = 8, MARKS = 12, NO_ARMY = -1 };

/* 2.2.4 76ab:0bac. Sorts the leading used entries of eight army numbers (-1 for none) by type, highest first. It
   counts the used entries without checking that they come first, and starts over after every swap. */
void w2d_sortArmyIndicesByType(int16_t *indices, const W2DArmy *armies)
{
    int16_t used = 0;
    for (int16_t i = 0; i < GROUP_SIZE; ++i) {
        if (indices[i] != NO_ARMY)
            ++used;
    }
    if (used <= 1)
        return;
    for (int16_t i = 0; i < used - 1;) {
        if (armies[indices[i]].type < armies[indices[i + 1]].type) {
            int16_t swap = indices[i];
            indices[i] = indices[i + 1];
            indices[i + 1] = swap;
            i = 0;
        } else {
            ++i;
        }
    }
}

/* Whether army b, at place i, moves ahead of army a before it. */
static int goes_before(const W2DArmy *b, const W2DArmy *a, const int8_t *priority, uint8_t current, int16_t moved)
{
    uint8_t group_b = b->bytes14to17[3], group_a = a->bytes14to17[3];
    if (group_b < group_a && current && moved)
        return 1;
    if (group_b > group_a)
        return 1;
    return group_b == group_a && priority[b->type] > priority[a->type];
}

/* 2.2.4 76ab:0c8d. W3 sortGroup (War3/select.cpp:511): an insertion sort of a list of armies by group number, then by
   the display priority of the first army's owner. With moved set, armies of the current group (or the selected army)
   move ahead of lower group numbers. The current-group marks stay with the places, not with the armies. Fewer than
   two armies need no sort. */
void w2d_sortGroup(const W2DArmyOrders *orders, W2DArmy **group, int16_t count, int16_t moved)
{
    const W2DArmyMap *map = orders->map;
    uint8_t current[MARKS];
    if (count <= 1)
        return;
    for (int16_t i = 0; i < count; ++i) {
        current[i] = 0;
        for (int16_t j = 0; j < orders->group_count && map->group_mode; ++j) {
            if (group[i] == map->group[j]) {
                current[i] = 1;
                break;
            }
        }
        if (group[i] == map->selected)
            current[i] = 1;
    }
    const int8_t *priority = w2d_getDispPri(orders->army_priorities, group[0]->owner);
    for (int16_t i = 1; i < count; ++i) {
        if (!goes_before(group[i], group[i - 1], priority, current[i], moved))
            continue;
        for (int16_t j = i; j > 0 && goes_before(group[j], group[j - 1], priority, current[j], moved); --j) {
            W2DArmy *swap = group[j];
            group[j] = group[j - 1];
            group[j - 1] = swap;
        }
    }
}

/* 2.2.4 76ab:0c76. W3 sortFindGroup (War3/select.cpp:500): sorts the armies last found on a square. */
void w2d_sortFindGroup(W2DArmyOrders *orders, int16_t count, int16_t moved)
{
    w2d_sortGroup(orders, orders->occupants, count, moved);
}

/* 2.2.4 76ab:0c54. W3 sortCurrentGroup (War3/select.cpp:491): sorts the selected group, when one is selected. */
void w2d_sortCurrentGroup(W2DArmyOrders *orders)
{
    if (orders->map->group_mode)
        w2d_sortGroup(orders, orders->map->group, orders->group_count, 0);
}
