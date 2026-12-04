#include "pilot_k.h"

/* The original data is little-endian 16-bit words in byte blocks with its own layout. */
static int16_t getWord(const uint8_t *p, uint16_t at) { return (int16_t)(uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }

/* 4fef:0dcb (FUN_4fef_0dcb) - bit i is set when neighbour i of tile (x, y) is off the 112 x 156 map or is tile 6 in the
   random-map workspace (the block the far pointer at 451b:002a points at). The 8 neighbour deltas are word pairs
   from workspace +0xbc; tiles are bytes at +0x6120 + y * 0x70 + x, with 16-bit offset arithmetic. */
uint16_t w2c_workspaceNeighbourMaskWaterOrEdge(int16_t x, int16_t y, const uint8_t *workspace)
{
    uint16_t mask = 0;
    for (int16_t i = 0; i < 8; ++i) {
        int16_t nx = (int16_t)(x + getWord(workspace, (uint16_t)(0xbc + i * 4)));
        int16_t ny = (int16_t)(y + getWord(workspace, (uint16_t)(0xbe + i * 4)));
        int blocked = nx < 0 || ny < 0 || nx >= 0x70 || ny >= 0x9c;
        if (workspace[(uint16_t)(ny * 0x70 + nx + 0x6120)] == 6)
            blocked = 1;
        if (blocked)
            mask |= (uint16_t)(1u << i);
    }
    return mask;
}

/* 4fef:0ee3 (FUN_4fef_0ee3) - bit i is set when neighbour i of tile (x, y) lies on the 112 x 156 map and either its
   flag byte (112 per row, low 5 bits) is non-zero or its terrain class is 1. The 8 neighbour deltas are word pairs at
   workspace +0xdc (the block the far pointer at 451b:002a points at); the class is classes[low byte of the map word],
   map words being 224 bytes per row. */
uint16_t w2c_mapNeighbourMaskFlaggedOrClassOne(int16_t x, int16_t y, const uint8_t *workspace, const uint8_t *flags,
                                               const uint8_t *map, const uint8_t *classes)
{
    uint16_t mask = 0;
    for (int16_t i = 0; i < 8; ++i) {
        int16_t nx = (int16_t)(x + getWord(workspace, (uint16_t)(0xdc + i * 4)));
        int16_t ny = (int16_t)(y + getWord(workspace, (uint16_t)(0xde + i * 4)));
        if (nx < 0 || ny < 0 || nx >= 0x70 || ny >= 0x9c)
            continue;
        if ((flags[(uint16_t)(ny * 0x70 + nx)] & 0x1f) != 0 || classes[map[(uint16_t)(ny * 0xe0 + nx * 2)]] == 1)
            mask |= (uint16_t)(1u << i);
    }
    return mask;
}

/* 5db9:0dc9 (ai_debug_log) - does nothing; the original is an empty stub. */
void w2c_aiDebugLog(void) {}

/* 59bf:0ccd (FUN_59bf_0ccd) - does nothing; the original is an empty stub. */
void w2c_emptyFunction59bf0ccd(void) {}
