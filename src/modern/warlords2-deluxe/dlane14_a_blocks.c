#include "dlane14_a.h"

#include <string.h>

/* Block-form adapters for the Lane 14a functions: they only move the DOS 2.2.4 globals in and out. */

enum { SIDE = 0x110, COUNT = 0x181, PRIORITIES = 0x60b, QUESTS = 0x1103, QUEST_SIZE = 12, TABLE = 1000,
       ARMY_BASE = 0x8880, ARMY_SIZE = 22, TILE_SEGMENT = 0x2dc1, STATE_SEGMENT = 0x3ba8, GROUP = 8 };

typedef struct {
    W2DArmyMap map;
    W2DArmyOrders orders;
    W2DArmy *previous; /* Only ever cleared: any far pointer there stands as a non-null mark. */
} Selection;

static int16_t rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint32_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* A far pointer into the army table, or null. */
static W2DArmy *army_at(const uint8_t *cell, uint8_t *armies)
{
    uint16_t offset = (uint16_t)rd16(cell, 0), segment = (uint16_t)rd16(cell, 2);
    return offset | segment ? (W2DArmy *)armies + (uint16_t)(offset - ARMY_BASE) / ARMY_SIZE : NULL;
}

static uint32_t far_army(const W2DArmy *army, const uint8_t *armies)
{
    if (!army)
        return 0;
    uint32_t index = (uint32_t)(army - (const W2DArmy *)armies);
    return (uint32_t)TILE_SEGMENT << 16 | (uint16_t)(ARMY_BASE + ARMY_SIZE * index);
}

static void put_far(uint8_t *cell, const W2DArmy *army, const uint8_t *armies)
{
    uint32_t at = far_army(army, armies);
    wr16(cell, 0, (uint16_t)at);
    wr16(cell, 2, (uint16_t)(at >> 16));
}

static void open_selection(Selection *s, const uint8_t *state, uint8_t *armies, const uint8_t *group,
                           const uint8_t *selected, const uint8_t *grouped, const uint8_t *group_count)
{
    memset(s, 0, sizeof *s);
    s->map.armies = (W2DArmy *)armies;
    s->map.army_count = rd16(state, COUNT);
    s->map.selected = army_at(selected, armies);
    s->map.group_mode = *grouped;
    for (int i = 0; i < GROUP; ++i)
        s->map.group[i] = army_at(group + 4 * i, armies);
    s->orders.map = &s->map;
    s->orders.army_priorities = (const int8_t *)state + PRIORITIES;
    s->orders.group_count = group_count ? rd16(group_count, 0) : 0;
}

uint32_t w2d_getDispPriBlocks(const uint8_t *state, int16_t side)
{
    const int8_t *rows = (const int8_t *)state + PRIORITIES;
    return (uint32_t)STATE_SEGMENT << 16 | (uint16_t)(PRIORITIES + (w2d_getDispPri(rows, side) - rows));
}

int16_t w2d_armyNumberBlocks(const uint8_t *state, const uint8_t *armies, const uint8_t *army)
{
    return w2d_armyNumber((const W2DArmy *)armies, rd16(state, COUNT), (const W2DArmy *)army);
}

/* tiles is the whole tile segment, the army table at its offset 0x8880. */
uint32_t w2d_findArmyOrClearTileBlocks(const uint8_t *state, uint8_t *tiles, const uint8_t *at)
{
    W2DPoint point = {rd16(at, 0), rd16(at, 2)};
    uint8_t *armies = tiles + ARMY_BASE;
    return far_army(w2d_findArmyOrClearTile((W2DArmy *)armies, rd16(state, COUNT), tiles, &point), armies);
}

void w2d_announceNewArmyBlocks(const uint8_t *armies, const uint8_t *army)
{
    w2d_announceNewArmy((const W2DArmy *)armies, (const W2DArmy *)army);
}

uint32_t w2d_msgAddArmyBlocks(uint8_t *state, uint8_t *armies)
{
    W2DArmyMap map;
    W2DVictory world;
    W2DProduction p;
    memset(&map, 0, sizeof map);
    memset(&world, 0, sizeof world);
    memset(&p, 0, sizeof p);
    map.armies = (W2DArmy *)armies;
    map.army_count = rd16(state, COUNT);
    world.map = &map;
    world.side = rd16(state, SIDE);
    p.world = &world;
    p.capacity = TABLE;
    W2DArmy *army = w2d_msgAddArmy(&p);
    wr16(state, COUNT, (uint16_t)map.army_count);
    return far_army(army, armies);
}

uint8_t w2d_stackHasArmyTypeBlocks(const uint8_t *state, const uint8_t *armies, int16_t x, int16_t y, int16_t type)
{
    return w2d_stackHasArmyType((const W2DArmy *)armies, rd16(state, COUNT), x, y, type);
}

/* list holds count far pointers into the army table; they come back in the sorted order. */
void w2d_sortGroupBlocks(int16_t count, uint8_t *list, int16_t moved, const uint8_t *state, uint8_t *armies,
                         const uint8_t *group, const uint8_t *selected, const uint8_t *grouped,
                         const uint8_t *group_count)
{
    static Selection s;
    W2DArmy *order[GROUP];
    open_selection(&s, state, armies, group, selected, grouped, group_count);
    for (int16_t i = 0; i < count; ++i)
        order[i] = army_at(list + 4 * i, armies);
    w2d_sortGroup(&s.orders, order, count, moved);
    for (int16_t i = 0; i < count; ++i)
        put_far(list + 4 * i, order[i], armies);
}

void w2d_sortFindGroupBlocks(int16_t count, int16_t moved, const uint8_t *state, uint8_t *armies, uint8_t *find,
                             const uint8_t *group, const uint8_t *selected, const uint8_t *grouped,
                             const uint8_t *group_count)
{
    static Selection s;
    open_selection(&s, state, armies, group, selected, grouped, group_count);
    for (int i = 0; i < GROUP; ++i)
        s.orders.occupants[i] = army_at(find + 4 * i, armies);
    w2d_sortFindGroup(&s.orders, count, moved);
    for (int i = 0; i < GROUP; ++i)
        put_far(find + 4 * i, s.orders.occupants[i], armies);
}

void w2d_sortCurrentGroupBlocks(const uint8_t *state, uint8_t *armies, uint8_t *group, const uint8_t *selected,
                                const uint8_t *grouped, const uint8_t *group_count)
{
    static Selection s;
    open_selection(&s, state, armies, group, selected, grouped, group_count);
    w2d_sortCurrentGroup(&s.orders);
    for (int i = 0; i < GROUP; ++i)
        put_far(group + 4 * i, s.map.group[i], armies);
}

/* previous is the far pointer ds:0x8048; the selection and it are cleared, the quest record may be. */
void w2d_doActualDisbandBlocks(uint8_t *state, uint8_t *armies, const uint8_t *group, uint8_t *selected,
                               uint8_t *previous, uint8_t *grouped)
{
    static Selection s;
    open_selection(&s, state, armies, group, selected, grouped, NULL);
    s.previous = (W2DArmy *)previous;
    w2d_doActualDisband(&s.orders, &s.previous, state + QUESTS + QUEST_SIZE * rd16(state, SIDE));
    put_far(selected, s.map.selected, armies);
    if (!s.previous)
        memset(previous, 0, 4);
    *grouped = (uint8_t)s.map.group_mode;
}

void w2d_doDisbandBlocks(uint8_t *state, uint8_t *armies, const uint8_t *group, uint8_t *selected,
                         uint8_t *previous, uint8_t *grouped, const uint8_t *group_count, const uint8_t *text)
{
    static Selection s;
    open_selection(&s, state, armies, group, selected, grouped, group_count);
    s.previous = (W2DArmy *)previous;
    w2d_doDisband(&s.orders, &s.previous, state + QUESTS + QUEST_SIZE * rd16(state, SIDE), text);
    put_far(selected, s.map.selected, armies);
    if (!s.previous)
        memset(previous, 0, 4);
    *grouped = (uint8_t)s.map.group_mode;
}
