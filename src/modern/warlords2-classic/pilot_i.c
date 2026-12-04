#include "pilot_i.h"
#include "pilot_c.h"
#include "startup.h"

#define CITY_RECORD 0x41

static int16_t word_at(const uint8_t *p, unsigned at)
{
    return (int16_t)(p[at] | (p[at + 1] << 8));
}

/* 1.02 4c49:11f5 (terrain_near). 1 when any of the 8 neighbours of (x, y) that lies on the map (0..0x6f by
   0..0x9b) holds terrain byte `type` in the random-map workspace, else 0. workspace is the block the far pointer
   at 451b:002a points at: neighbour deltas (word pairs, stride 4) from +0xbc, tiles from +0x6120. */
int16_t w2c_terrainNear(int16_t x, int16_t y, int16_t type, const uint8_t *workspace)
{
    for (int16_t i = 0; i < 8; ++i) {
        int32_t nx = x + word_at(workspace, 0xbc + i * 4);
        int32_t ny = y + word_at(workspace, 0xbe + i * 4);
        if (nx < 0 || ny < 0 || (int16_t)nx > 0x6f || (int16_t)ny > 0x9b)
            continue;
        if ((int8_t)workspace[(uint16_t)((int16_t)ny * 0x70 + (int16_t)nx + 0x6120)] == type)
            return 1;
    }
    return 0;
}

/* 1.02 1555:1b2e. The original only releases the memory handle at 3f86 through mem_unlock; plain memory needs
   no unlock, so nothing is left to do. */
void w2c_unlockMapWorkspace(void)
{
}

/* 1.02 1b62:0e9b. A stub: the original returns at once. */
void w2c_emptyHook1b62(void)
{
}

/* 1.02 5132:0014. Fills the 8 side-name slots (20 bytes each, at data offset 0) by copying, for side i, the
   string at workspace +0x764 + i*100 + n*20 where n is a roll of 0..4. */
void w2c_rollSideNameSlots(W2cRandom *r, uint8_t *names, const uint8_t *workspace)
{
    for (int16_t i = 0; i < 8; ++i) {
        int16_t n = w2c_dice(r, 1, 5, -1);
        const uint8_t *src = workspace + (uint16_t)(0x764 + i * 100 + n * 20);
        uint8_t *dst = names + i * 20;
        while ((*dst++ = *src++) != 0)
            ;
    }
}

/* 513d:1b3f (random_add_production). Rolls 2 to 4 (dice 2, 3) times to give a random city an extra production
   slot: a random magic unit type, with four bytes copied from its 62-byte army-type row (+0x18, +0x1a, +0x16,
   +0x1c). Cities already holding four units are skipped; at most 100 tries. cityCount is the word at 0x157b,
   cities the 65-byte records from 0x157d (units at +0x16, then four more 4-byte columns). */
void w2c_randomAddProduction(W2cRandom *r, const uint8_t *magicTable, const uint8_t *armyTable,
                             const uint8_t *cityCount, uint8_t *cities)
{
    int16_t wanted = w2c_dice(r, 2, 3, 0);
    int16_t tries = 0;
    while (wanted > 0 && tries < 100) {
        ++tries;
        int16_t city = w2c_dice(r, 1, word_at(cityCount, 0), -1);
        uint8_t *record = cities + (uint16_t)(city * CITY_RECORD);
        int16_t used = w2c_cityProductionCount((const W2cCityProduction *)(record + 0x16));
        if (used >= 4)
            continue;
        int16_t type = (int16_t)w2c_randomMagicalType(r, magicTable);
        uint8_t row[W2C_TYPE_BYTES] = {0};
        w2c_armytypeLookup(armyTable, type, row);
        record[0x16 + used] = (uint8_t)type;
        record[0x1a + used] = row[0x18];
        record[0x26 + used] = row[0x1a];
        record[0x1e + used] = row[0x16];
        record[0x22 + used] = row[0x1c];
        --wanted;
    }
}
