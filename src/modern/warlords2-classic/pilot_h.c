#include "pilot_h.h"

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

/* Army record a far pointer in the list points at; the pointers all point into the block of 22-byte army records
   that starts at offset 0x8880 of the army segment. */
static const uint8_t *armyRecord(const uint8_t *armies, const uint8_t *list, int i)
{
    return armies + (uint16_t)(get16(list, (uint16_t)(i * 4)) - 0x8880);
}

/* True when the pointer at position i has to move above the one before it: higher rank byte (+0x11) first, a lower
   one only when position i is marked and prefer_marked is set; on equal rank the larger signed table byte of the
   army type (+4) wins. */
static int mustMoveUp(const uint8_t *list, const uint8_t *armies, const uint8_t *type_table, const int *marked,
                      int prefer_marked, int row, int i)
{
    const uint8_t *cur = armyRecord(armies, list, i), *prev = armyRecord(armies, list, i - 1);
    if (cur[0x11] < prev[0x11] && marked[i] && prefer_marked)
        return 1;
    if (cur[0x11] > prev[0x11])
        return 1;
    if (cur[0x11] != prev[0x11])
        return 0;
    int8_t cur_value = (int8_t)type_table[(uint16_t)(row * 0x1d + (int8_t)cur[4])];
    int8_t prev_value = (int8_t)type_table[(uint16_t)(row * 0x1d + (int8_t)prev[4])];
    return cur_value > prev_value;
}

/* 1b62:0a03 (FUN_1b62_0a03) - insertion sort of count far pointers to army records by rank (see mustMoveUp). A
   pointer is marked when it equals one of the state table's first get16(state, 0) pointers (only while
   two_marked is set) or the single pointer at +0x64 (state is the block at ds:0x5dfe, see
   w2c_markStackArmyPointers). The row of the type table (29 bytes each, at ds 0x60b) is the first record's
   byte +5, 8 for 15. */
void w2c_sortArmyPointersByRank(int16_t count, uint8_t *list, int16_t prefer_marked, const uint8_t *state,
                                const uint8_t *two_marked, const uint8_t *armies, const uint8_t *type_table)
{
    int marked[8] = {0};
    int row = 0;
    for (int i = 0; i < count; ++i) {
        marked[i] = 0;
        for (int j = 0; j < (int16_t)get16(state, 0) && get16(two_marked, 0) != 0; ++j)
            if (get16(list, (uint16_t)(i * 4 + 2)) == get16(state, (uint16_t)(0x42 + j * 4)) &&
                get16(list, (uint16_t)(i * 4)) == get16(state, (uint16_t)(0x40 + j * 4))) {
                marked[i] = 1;
                break;
            }
        if (get16(list, (uint16_t)(i * 4 + 2)) == get16(state, 0x66) && get16(list, (uint16_t)(i * 4)) == get16(state, 0x64))
            marked[i] = 1;
    }
    if (count > 0) {
        row = (int8_t)armyRecord(armies, list, 0)[5];
        if (row == 0xf)
            row = 8;
    }
    for (int i = 1; i < count; ++i) {
        if (!mustMoveUp(list, armies, type_table, marked, prefer_marked, row, i))
            continue;
        for (int d = i; d > 0 && mustMoveUp(list, armies, type_table, marked, prefer_marked, row, d); --d)
            for (int k = 0; k < 4; ++k) {
                uint8_t t = list[d * 4 + k];
                list[d * 4 + k] = list[(d - 1) * 4 + k];
                list[(d - 1) * 4 + k] = t;
            }
    }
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
