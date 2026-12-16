#include "pilot_h.h"
#include "image_bridge.h"
#include "groups.h"

/* The original data is little-endian 16-bit words in byte blocks with its own layout. */
static uint16_t get16(const uint8_t *p, uint16_t at) { return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }
static void put16(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

/* 4c49:117d (FUN_4c49_117d) - 1 when any of the 8 neighbours of map tile (x, y) that lies on the map (0..0x6f by
   0..0x9b) has tile type 7. workspace is the block the far pointer at 451b:002a points at: neighbour deltas (word
   pairs, stride 4) at +0xbc, tiles at +0x6120 + y * 0x70 + x. */
int16_t w2c_mapWorkspaceNeighbourIsTile7(int16_t x, int16_t y, const uint8_t *workspace)
{
    for (int i = 0; i < 8; ++i) {
        int sx = x + (int16_t)get16(workspace, (uint16_t)(0xbc + i * 4));
        int sy = y + (int16_t)get16(workspace, (uint16_t)(0xbe + i * 4));
        if (sx < 0 || sy < 0 || (int16_t)sx > 0x6f || (int16_t)sy > 0x9b)
            continue;
        uint16_t at = (uint16_t)((uint16_t)((int16_t)sy * 0x70) + (uint16_t)(int16_t)sx + 0x6120);
        if (workspace[at] == 7)
            return 1;
    }
    return 0;
}

/* 623c:14d3 (FUN_623c_14d3) - from 8 army indices (-1 = none) record which armies are in play. state is the block at
   ds:0x5dfe: count of used entries (+0), lowest signed byte +7 of their army records (+2, starts 100), a table of
   8 far pointers to those records (+0x40, stride 4), and the first of them copied to +0x64. two_marked (ds:0x2bda)
   becomes 1 when two or more are used. army_segment is the segment word stored in each far pointer. */
void w2c_markStackArmyPointers(const uint8_t *sides, const uint8_t *armies, uint8_t *state, uint8_t *two_marked,
                               uint16_t army_segment)
{
    put16(two_marked, 0, 0);
    put16(state, 0, 0);
    put16(state, 2, 100);
    put16(state, 0x64, 0);
    put16(state, 0x66, 0);
    for (int i = 0; i < 8; ++i) {
        put16(state, (uint16_t)(0x40 + i * 4), 0);
        put16(state, (uint16_t)(0x42 + i * 4), 0);
        uint16_t index = get16(sides, (uint16_t)(i * 2));
        if (index == 0xffff)
            continue;
        int8_t value = (int8_t)armies[(uint16_t)((uint16_t)(index * 0x16 + 0x8887) - 0x8880)];
        if (value < (int16_t)get16(state, 2))
            put16(state, 2, (uint16_t)(int16_t)value);
        put16(state, 0, (uint16_t)(get16(state, 0) + 1));
    }
    if (get16(state, 0) == 0)
        return;
    if (get16(state, 0) == 1) {
        put16(state, 0x42, army_segment);
        put16(state, 0x40, (uint16_t)(get16(sides, 0) * 0x16 + 0x8880));
    } else {
        put16(two_marked, 0, 1);
        for (int i = 0; i < 8; ++i) {
            uint16_t index = get16(sides, (uint16_t)(i * 2));
            if (index == 0xffff)
                continue;
            put16(state, (uint16_t)(0x42 + i * 4), army_segment);
            put16(state, (uint16_t)(0x40 + i * 4), (uint16_t)(index * 0x16 + 0x8880));
        }
    }
    put16(state, 0x64, get16(state, 0x40));
    put16(state, 0x66, get16(state, 0x42));
}

/* The armies the far pointers name: one bridge army for each distinct offset (the lists hold the one army segment),
   loaded from armies + offset - 0x8880 as the original reads it, whatever its alignment. */
typedef struct {
    W2cBridge *b;
    const uint8_t *armies;
    uint16_t offset[32];
    int n;
} HPointers;

static W2cSelectedArmy *hArmy(HPointers *p, const uint8_t *far)
{
    uint16_t offset = get16(far, 0);
    for (int i = 0; i < p->n; ++i)
        if (p->offset[i] == offset)
            return &p->b->armies[i];
    p->offset[p->n] = offset;
    w2c_bridgeArmyIn(&p->b->armies[p->n], p->armies + (uint16_t)(offset - 0x8880));
    return &p->b->armies[p->n++];
}

static void hPut(const HPointers *p, uint8_t *far, const W2cSelectedArmy *army)
{
    put16(far, 0, p->offset[army - p->b->armies]);
}

static int hCount(int16_t count)
{
    return count < 0 ? 0 : count > 8 ? 8 : count;
}

/* The selection in the state block at ds:0x5dfe (group count +0, selected list +0x40 read only with two or more
   selected, current army +0x64), the mode word at ds:0x2bda and the unit-strength rows (3c04:0x60b). */
static void hLoad(HPointers *p, const uint8_t *state, const uint8_t *two_marked, const uint8_t *armies,
                  const uint8_t *type_table)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cSelection *s = &b->selection;
    p->b = b;
    p->armies = armies;
    p->n = 0;
    b->world.strength = (const int8_t *)type_table;
    b->world.group_count = (int16_t)get16(state, 0);
    s->multiple = (int16_t)get16(two_marked, 0);
    if (s->multiple)
        for (int j = 0; j < hCount(b->world.group_count); ++j)
            s->armies[j] = hArmy(p, state + 0x40 + 4 * j);
    s->leader = hArmy(p, state + 0x64);
}

/* 1.02 1b62:0a03: the live w2c_sortArmyPointersByRank on count far pointers in list. */
void w2c_sortArmyPointersByRankBlock(int16_t count, uint8_t *list, int16_t prefer_marked, const uint8_t *state,
                                     const uint8_t *two_marked, const uint8_t *armies, const uint8_t *type_table)
{
    HPointers p;
    W2cSelectedArmy *sorted[8] = {0};
    int n = hCount(count);
    hLoad(&p, state, two_marked, armies, type_table);
    for (int i = 0; i < n; ++i)
        sorted[i] = hArmy(&p, list + 4 * i);
    w2c_sortArmyPointersByRank(&p.b->turn, sorted, n, prefer_marked);
    for (int i = 0; i < n; ++i)
        hPut(&p, list + 4 * i, sorted[i]);
}

/* 1.02 1b62:09ec: the live w2c_sortStackArmyListByRank on the tile list at ds:0x5e1e (state +0x20). */
void w2c_sortStackArmyListByRankBlock(int16_t count, int16_t preferMarked, uint8_t *state, const uint8_t *twoMarked,
                                      const uint8_t *armies, const uint8_t *typeTable)
{
    HPointers p;
    int n = hCount(count);
    hLoad(&p, state, twoMarked, armies, typeTable);
    for (int i = 0; i < n; ++i)
        p.b->world.tile_armies[i] = hArmy(&p, state + 0x20 + 4 * i);
    w2c_sortStackArmyListByRank(&p.b->turn, n, preferMarked);
    for (int i = 0; i < n; ++i)
        hPut(&p, state + 0x20 + 4 * i, p.b->world.tile_armies[i]);
}

/* 1.02 1b62:09ce: the live w2c_sortCurrentStackByRank on the selected list at ds:0x5e3e (state +0x40). */
void w2c_sortCurrentStackByRankBlock(const uint8_t *twoMarked, uint8_t *state, const uint8_t *armies,
                                     const uint8_t *typeTable)
{
    HPointers p;
    hLoad(&p, state, twoMarked, armies, typeTable);
    w2c_sortCurrentStackByRank(&p.b->turn);
    if (p.b->selection.multiple)
        for (int j = 0; j < hCount(p.b->world.group_count); ++j)
            hPut(&p, state + 0x40 + 4 * j, p.b->selection.armies[j]);
}

/* 484e:0aed (diplomatic_rating) - list the sides whose present word (ds 0x137, 8 words) is set into sides, store
   how many in count, sort them by their rating word (ds 0x10e3, signed, stable insertion sort, lowest first), then
   write the slot numbers for that many sides into slots: 1 -> 0; 2 -> 0,7; 3 -> 0,3,7; 4 -> 0,1,5,7; 5 -> 0,1,3,5,7;
   6 -> 0,1,3,5,6,7; 7 -> 0,1,3,4,5,6,7; 8 -> 0..7. */
void w2c_sortPresentSidesByRating(uint8_t *count, uint8_t *sides, uint8_t *slots, const uint8_t *present,
                                  const uint8_t *rating)
{
    static const uint8_t pattern[8][8] = {{0},          {0, 7},          {0, 3, 7},          {0, 1, 5, 7},
                                          {0, 1, 3, 5, 7}, {0, 1, 3, 5, 6, 7}, {0, 1, 3, 4, 5, 6, 7}, {0, 1, 2, 3, 4, 5, 6, 7}};
    int n = 0;
    for (int i = 0; i < 8; ++i)
        if (get16(present, (uint16_t)(i * 2)) != 0)
            put16(sides, (uint16_t)(n++ * 2), (uint16_t)i);
    put16(count, 0, (uint16_t)n);
    for (int i = 1; i < (int16_t)get16(count, 0); ++i)
        for (int c = i; c > 0; --c) {
            uint16_t a = get16(sides, (uint16_t)(c * 2)), b = get16(sides, (uint16_t)((c - 1) * 2));
            if (!((int16_t)get16(rating, (uint16_t)(a * 2)) < (int16_t)get16(rating, (uint16_t)(b * 2))))
                break;
            put16(sides, (uint16_t)(c * 2), b);
            put16(sides, (uint16_t)((c - 1) * 2), a);
        }
    uint16_t k = (uint16_t)(get16(count, 0) - 1);
    if (k < 8)
        for (int i = 0; i <= k; ++i)
            put16(slots, (uint16_t)(i * 2), pattern[k][i]);
}
