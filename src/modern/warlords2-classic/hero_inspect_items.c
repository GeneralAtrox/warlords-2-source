#include "army_stack_dialogs.h"

/* The hero dialog's item counts, WARLORD2.EXE 1.02 overlay 6c1b (War3/aiscan.cpp's
 * aCountItemsHeroCarrying is the later version of 0c27). Items are the 22 records of
 * 29 bytes at 3c04:0xcfd: kind (+0), amount (+1, signed), state (+2, 3 when an army
 * holds it) and that army's index (+3). */

enum { KIND = 0, AMOUNT = 1, STATE = 2, HOLDER = 3, HELD = 3 };

static int held_by(const uint8_t *item, int16_t army)
{
    return item[STATE] == HELD && (int16_t)(item[HOLDER] | item[HOLDER + 1] << 8) == army;
}

int16_t w2c_countHeroCarriedItems(const uint8_t *items, int16_t army)
{
    int16_t total = 0;
    for (int i = 0; i < W2C_ITEMS; ++i) {
        const uint8_t *item = items + i * W2C_ITEM_SIZE;
        if (!held_by(item, army))
            continue;
        if (item[KIND] == 8)
            total = (int16_t)(total + 1);
        else if (item[KIND] == 2)
            total = (int16_t)(total + (int8_t)item[AMOUNT]);
    }
    return total;
}

int16_t w2c_countTileGroundItems(const uint8_t *items, int16_t army)
{
    int16_t total = 0;
    for (int i = 0; i < W2C_ITEMS; ++i) {
        const uint8_t *item = items + i * W2C_ITEM_SIZE;
        if (held_by(item, army) && item[KIND] == 1)
            total = (int16_t)(total + (int8_t)item[AMOUNT]);
    }
    return total;
}
