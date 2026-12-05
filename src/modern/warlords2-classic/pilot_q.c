#include "pilot_q.h"
#include "pilot_e.h"
#include "pilot_h.h"
#include "pilot_k.h"


static uint16_t rd16(const uint8_t *p, uint16_t at) { return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }
static void wr16(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

/* 1.02 1b62:09ec (FUN_1b62_09ec): sorts the 8 far army pointers at ds:0x5e1e by rank. That list is the 32 bytes at
   +0x20 of the block at ds:0x5dfe (the marked-pointer state), so it is sortArmyPointersByRank (1b62:0a03) on
   state+0x20 with that same state. */
void w2c_sortStackArmyListByRank(int16_t count, int16_t preferMarked, uint8_t *state, const uint8_t *twoMarked,
                                 const uint8_t *armies, const uint8_t *typeTable)
{
    w2c_sortArmyPointersByRank(count, state + 0x20, preferMarked, state, twoMarked, armies, typeTable);
}

/* 1.02 4fef:0f72 (FUN_4fef_0f72): 1 when the neighbour blocked-mask of map tile (x, y) (4fef:0c9d) maps, through
   the signed byte table at workspace +0x264, to a 4-byte entry at +0x4e4 whose first word is 0x24, 0x20, 0x26 or
   0x28. workspace is the block the far pointer at 451b:002a points at; offsets are 16-bit as in the original. */
int16_t w2c_mapBlockedMaskTileKindListed(int16_t x, int16_t y, const uint8_t *workspace)
{
    uint16_t mask = w2c_mapNeighbourTerrainBlockedMask(workspace, x, y);
    int8_t index = (int8_t)workspace[(uint16_t)(mask + 0x264)];
    uint16_t kind = rd16(workspace, (uint16_t)((uint16_t)(index * 4) + 0x4e4));
    return kind == 0x24 || kind == 0x20 || kind == 0x26 || kind == 0x28 ? 1 : 0;
}

/* Shared body of 623c:12c9 and 623c:13b2. Walks the armies (22-byte records at 2e1d:0x8880, count word at
   3c04:0x181) from the last down and keeps up to 8 indices of the current side's armies on (x, y), others
   being filtered by the order byte (+0xe, high nibble bits 4..6 and low nibble) when useOrder is set and by
   the signed byte at +moveOffset against minMoves (0 = no limit). The index list is -1 filled; when anything
   was found markStackArmyPointers (623c:14d3) runs on it, and the 8 words are copied to out when out is set. */
static int16_t collectStack(int16_t x, int16_t y, uint8_t *out, int useOrder, int16_t orderHigh, int16_t orderLow,
                            int16_t minMoves, uint16_t moveOffset, const uint8_t *side, const uint8_t *armyCount,
                            const uint8_t *armies, uint8_t *state, uint8_t *twoMarked)
{
    uint8_t list[16];
    int16_t found = 0;
    uint16_t n = rd16(armyCount, 0);
    for (int i = 0; i < 8; ++i)
        wr16(list, (uint16_t)(i * 2), 0xffff);
    while (n != 0) {
        const uint8_t *a;
        --n;
        a = armies + (uint16_t)(n * 0x16);
        if (a[5] != side[0] || (int16_t)rd16(a, 0) != x || (int16_t)rd16(a, 2) != y)
            continue;
        if (useOrder && (((a[0xe] >> 4) & 7) != orderHigh || (a[0xe] & 0xf) != orderLow))
            continue;
        if (minMoves != 0 && (int8_t)a[moveOffset] < minMoves)
            continue;
        wr16(list, (uint16_t)(found * 2), n);
        if (++found >= 8)
            break;
    }
    if (found != 0)
        w2c_markStackArmyPointers(list, armies, state, twoMarked, 0x1e1d);
    if (out != NULL) {
        for (int i = 0; i < 8; ++i)
            wr16(out, (uint16_t)(i * 2), rd16(list, (uint16_t)(i * 2)));
    }
    return found;
}

/* 1.02 623c:12c9 (FUN_623c_12c9): collects the current side's armies standing on (x, y), up to 8, whose moves
   byte (+7) is at least minMoves when that is not 0. Returns how many; out (may be NULL) gets the 8 indices. */
int16_t w2c_collectStackAtTile(int16_t x, int16_t y, uint8_t *out, int16_t minMoves, const uint8_t *side,
                               const uint8_t *armyCount, const uint8_t *armies, uint8_t *state, uint8_t *twoMarked)
{
    return collectStack(x, y, out, 0, 0, 0, minMoves, 7, side, armyCount, armies, state, twoMarked);
}

/* 1.02 623c:13b2 (ai_collect_stack): as collectStackAtTile, and the army's order byte (+0xe) must have bits 4..6
   equal to orderHigh and its low nibble equal to orderLow; the moves byte tested is +6. */
int16_t w2c_collectStackAtTileByOrder(int16_t x, int16_t y, uint8_t *out, int16_t orderHigh, int16_t orderLow,
                                      int16_t minMoves, const uint8_t *side, const uint8_t *armyCount,
                                      const uint8_t *armies, uint8_t *state, uint8_t *twoMarked)
{
    return collectStack(x, y, out, 1, orderHigh, orderLow, minMoves, 6, side, armyCount, armies, state, twoMarked);
}

/* 1.02 4fef:0a4b (FUN_4fef_0a4b): settles the random map's terrain flags. flags is the 112 x 156 byte array at
   0158:0 (low 5 bits), map the word array at 0160:0 (224 bytes per row), classes the table at 3c04:0x710 and
   workspace the block the far pointer at 451b:002a points at. Every flagged tile takes its neighbour mask
   (4fef:0ee3): a negative byte at workspace +0x364 + mask rolls 1d10 and writes a map byte from +0x624 (and
   tile 7 at +0x6120) or from +0x5d8, by the parity of x + y; otherwise the flag becomes that byte plus 1. Then
   1d10+10 random flagged tiles of kind 2 become 0x11 and 1d10+10 of kind 1 become 0x10 (10000 tries each). */
void w2c_randomMapSettleTerrainFlags(W2cRandom *random, uint8_t *workspace, uint8_t *flags, uint8_t *map,
                                     const uint8_t *classes)
{
    for (int16_t y = 0; y < 0x9c; ++y) {
        for (int16_t x = 0; x < 0x70; ++x) {
            uint16_t at = (uint16_t)(y * 0x70 + x);
            uint16_t mask, parity;
            int8_t entry;
            if ((flags[at] & 0x1f) == 0)
                continue;
            mask = w2c_mapNeighbourMaskFlaggedOrClassOne(x, y, workspace, flags, map, classes);
            parity = ((x + y) & 1) == 0 ? 1 : 0;
            entry = (int8_t)workspace[(uint16_t)(mask + 0x364)];
            if (entry < 0) {
                uint16_t cell = (uint16_t)(y * 0xe0 + x * 2);
                if (w2c_dice(random, 1, 10, 0) <= 5) {
                    map[cell] = workspace[(uint16_t)(parity * 2 + 0x624)];
                    workspace[(uint16_t)(at + 0x6120)] = 7;
                } else {
                    map[cell] = workspace[(uint16_t)(parity * 2 + 0x5d8)];
                }
            } else {
                flags[at] = (uint8_t)((flags[at] & 0xe0) | ((entry + 1) & 0x1f));
            }
        }
    }
    for (int pass = 0; pass < 2; ++pass) {
        int16_t rounds = w2c_dice(random, 1, 10, 10);
        for (int16_t round = 0; round < rounds; ++round) {
            for (int16_t tries = 0; tries < 10000; ++tries) {
                int16_t x = w2c_dice(random, 1, 0x70, -1);
                int16_t y = w2c_dice(random, 1, 0x9c, -1);
                uint16_t at = (uint16_t)(y * 0x70 + x);
                if ((flags[at] & 0x1f) == (pass == 0 ? 2 : 1)) {
                    flags[at] = (uint8_t)((flags[at] & 0xe0) | (pass == 0 ? 0x11 : 0x10));
                    break;
                }
            }
        }
    }
}
