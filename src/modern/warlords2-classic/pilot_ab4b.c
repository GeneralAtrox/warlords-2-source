#include "pilot_ab4.h"

#include <string.h>

#include "pilot_a.h"

static uint16_t w16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void p16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 7563:0943 (FUN_7563_0943): puts item (a record of 0x1d bytes at 3c04:0xce9) down at pos (x word, y word). On
   terrain type 2 (water) the item is cleared (kind byte +0x16 = 0) and a splash plays unless it is a computer's
   turn; elsewhere it becomes a lying item (kind 1, no carrier, x at +0x19, y at +0x1b). A negative item does
   nothing. terrain is the 156x224-byte tile map (2 bytes a tile, the low byte is the tile id), terrainTable
   3c04:0x710. */
void w2c_dropHeroItemBlock(const uint8_t *pos, int16_t item, const uint8_t *terrain, const uint8_t *terrainTable,
                           uint8_t *items, const uint8_t *currentSide, const uint8_t *sideTypes,
                           const uint8_t *humanOverride)
{
    uint16_t x = w16(pos, 0), y = w16(pos, 2);
    int16_t type = (int8_t)terrainTable[terrain[(uint16_t)((uint16_t)(y * 0xe0) + (uint16_t)(x * 2))]];
    uint8_t *it;

    if (item < 0)
        return;
    it = items + (uint16_t)(item * 0x1d);
    if (type == 2) {
        it[0x16] = 0;
        if (!w2c_isComputerTurn(currentSide, sideTypes, humanOverride))
            W2C_CALL(w2c_soundSplashBlocksab4)();
    } else {
        it[0x16] = 1;
        p16(it, 0x17, 0);
        p16(it, 0x19, x);
        p16(it, 0x1b, y);
    }
}

/* 796c:03d9 (list_carried_items): fills the list (30 words at ds:0x4bfc, item indices), the names (30 strings of
   32 bytes at ds:0x483c) and the count (ds:0x482e) by mode: 0 clears the lists; 2 the items carried by the army
   (kind 3, carrier word = the army's index, found by its place in the army block, -1 when it is not there);
   3 the lying items (kind 1) at (x, y); 6 the carried items then the lying items at the army's own position;
   1, 4 and 5 leave the count 0. Mode 7 (card texts read from files) is not here. army is the far pointer
   argument, armies the block at 2e1d:0x8880 (22 bytes an army). */
void w2c_listHeroInventoryBlock(int16_t mode, int16_t x, int16_t y, const uint8_t *army, uint8_t *count,
                                uint8_t *names, uint8_t *list, const uint8_t *items, const uint8_t *armyCount,
                                const uint8_t *armies)
{
    int16_t di = 0, i;
    int pass;

    p16(count, 0, 0);
    if ((uint16_t)mode > 7 || mode == 1 || mode == 4 || mode == 5 || mode == 7)
        return;
    if (mode == 0) {
        for (i = 0; i < 0x1e; i++) {
            p16(list, (uint16_t)(i * 2), 0);
            names[i * 32] = 0;
        }
        return;
    }
    if (mode == 2 || mode == 6) {
        for (di = (int16_t)w16(armyCount, 0); di != 0;) {
            di--;
            if (army == armies + (uint16_t)(di * 0x16))
                goto found;
        }
        di = -1;
found:
        if (mode == 6) {
            x = (int16_t)w16(army, 0);
            y = (int16_t)w16(army, 2);
        }
    }
    for (pass = 0; pass < 2; pass++) {
        if (pass == 0 && mode == 3)
            continue;
        if (pass == 1 && mode == 2)
            break;
        for (i = 0; i < 0x16; i++) {
            const uint8_t *it = items + (uint16_t)(i * 0x1d);
            if (pass == 0 ? (it[0x16] != 3 || (int16_t)w16(it, 0x17) != di)
                          : (it[0x16] != 1 || (int16_t)w16(it, 0x19) != x || (int16_t)w16(it, 0x1b) != y))
                continue;
            p16(list, (uint16_t)(w16(count, 0) * 2), (uint16_t)i);
            strcpy((char *)names + (uint16_t)(w16(count, 0) * 32), (const char *)it);
            p16(count, 0, (uint16_t)(w16(count, 0) + 1));
        }
    }
}

/* 7563:09f7 (FUN_7563_09f7): the selected army (far pointer ds:0x5e5e, x and y words first) puts down the standard
   it carries. Nothing happens on terrain types 2, 3, 10 or 11 or when the tile's flag byte has bit 6 set. Otherwise
   the army's carried items are listed (mode 2) and the one whose index is the current side's (the side's standard)
   is placed on the army's tile (kind 1, no carrier, the tile's flag bit 6 set) and redrawn; either way the final
   refresh runs. flags is the 112x156 flag-byte map at 29d9:0.
   NOT PROVEN: the original's final refresh (8065:0174) walks the UI widget table through far pointers stored in
   far pointers and does not return in the checker (only the early-return branches matched). */
void w2c_plantStandardBlock(uint8_t **armyCell, const uint8_t *terrainTable, const uint8_t *terrain, uint8_t *flags,
                            uint8_t *items, const uint8_t *side, uint8_t *count, uint8_t *names, uint8_t *list,
                            const uint8_t *armyCount, const uint8_t *armies)
{
    const uint8_t *a = *armyCell;
    uint16_t x, y;
    int16_t type, k;

    if (a == NULL)
        return;
    x = w16(a, 0);
    y = w16(a, 2);
    type = (int8_t)terrainTable[terrain[(uint16_t)((uint16_t)(y * 0xe0) + (uint16_t)(x * 2))]];
    if (type == 2 || type == 3 || type == 10 || type == 11)
        return;
    if ((flags[(uint16_t)((uint16_t)(y * 0x70) + x)] >> 6) & 1)
        return;
    w2c_listHeroInventoryBlock(2, 0, 0, a, count, names, list, items, armyCount, armies);
    for (k = 0; k < (int16_t)w16(count, 0); k++) {
        uint8_t *it;
        if ((int16_t)w16(list, (uint16_t)(k * 2)) != (int16_t)w16(side, 0))
            continue;
        it = items + (uint16_t)((int16_t)w16(list, (uint16_t)(k * 2)) * 0x1d);
        p16(it, 0x19, x);
        p16(it, 0x1b, y);
        it[0x16] = 1;
        p16(it, 0x17, 0);
        flags[(uint16_t)((uint16_t)(y * 0x70) + x)] |= 0x40;
        W2C_CALL(w2c_standardPlacedRedrawBlocksab4)();
        break;
    }
    W2C_CALL(w2c_standardPlacedFinishBlocksab4)();
}
