#include "pilot_ab1.h"

#include "pilot_n.h"
#include "pilot_r.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Block offset of a field of city `city` (see pilot_ab1.c). */
static uint16_t cityAt(int16_t city, uint16_t field)
{
    return (uint16_t)((uint16_t)(city * 0x41) + field);
}

/* Sets the owner nibble (low four bits of the high byte) of the four terrain words of the 2x2 cell block whose
   upper left is (x, y); the terrain block is segment 0x160, 0xe0 bytes a row. */
static void setCityCells(uint8_t *terrain, int16_t x, int16_t y, int16_t owner)
{
    static const uint16_t cell[4] = {1, 0xe3, 0xe1, 3};
    for (int k = 0; k < 4; k++) {
        uint16_t at = (uint16_t)((uint16_t)(y * 0xe0) + (uint16_t)(x * 2) + cell[k]);
        terrain[at] = (uint8_t)((terrain[at] & 0xf0) | (owner & 0xf));
    }
}

/* 1.02 623c:0398 (build_ai_city_connections): clears the AI block at ds:0x40ea (600 neighbour bytes of 0xff, then 600
   cost bytes of 0), makes the current side (0x168:0x110) 0 and sets the terrain for it (1555:0d9e with 0, 1). For
   each city it reports progress (8065:1463, 5 * (20 * city / count) when that changes), makes it ownerless in the
   city record and in the owner nibbles of its four map cells, scans distance 45 from it (1555:1ab9, status 1, bonus 0),
   selects its neighbours into the six-byte rows (selectCityNeighbours); with none reachable it scans to distance 60
   and selects again. The owner is put back after each city; at the end progress 100 is reported and the side is
   restored. */
void w2c_buildCityNeighboursBlock(uint8_t *side, const uint8_t *pathReady, uint8_t **pathHandle,
                                  uint8_t **pathPointer, uint8_t *cities, uint8_t *terrain, uint8_t *ai)
{
    int16_t saved = (int16_t)word16(side, 0), shown = 0;
    for (int16_t i = 0x64; i-- > 0;)
        for (int16_t j = 6; j-- > 0;) {
            ai[(uint16_t)(i * 6 + j)] = 0xff;
            ai[(uint16_t)(0x258 + i * 6 + j)] = 0;
        }
    put16(side, 0, 0);
    W2C_CALL(w2c_setTerrainBlocksAb1)((int16_t)word16(side, 0), 1);
    for (int16_t i = 0; word16(cities, 0) > (uint16_t)i; i++) {
        int16_t owner = (int8_t)cities[cityAt(i, 0x17)];
        int16_t x = (int16_t)word16(cities, cityAt(i, 2)), y = (int16_t)word16(cities, cityAt(i, 4));
        int16_t percent = (int16_t)((int16_t)(i * 0x14) / (int16_t)word16(cities, 0));
        if (shown != percent) {
            shown = percent;
            W2C_CALL(w2c_progressBarBlocksAb1)((int16_t)(shown * 5));
        }
        cities[cityAt(i, 0x17)] = (uint8_t)word16(side, 0);
        setCityCells(terrain, x, y, (int16_t)word16(side, 0));
        W2C_CALL(w2c_scanThisArmyLocBlocks)(0x2d, x, y, 1, 0);
        if (w2c_selectCityNeighboursBlock(i, ai + (uint16_t)(i * 6), ai + (uint16_t)(0x258 + i * 6), pathReady,
                                          pathHandle, pathPointer, cities) == 0) {
            W2C_CALL(w2c_scanThisArmyLocBlocks)(0x3c, x, y, 1, 0);
            w2c_selectCityNeighboursBlock(i, ai + (uint16_t)(i * 6), ai + (uint16_t)(0x258 + i * 6), pathReady,
                                          pathHandle, pathPointer, cities);
        }
        cities[cityAt(i, 0x17)] = (uint8_t)owner;
        setCityCells(terrain, x, y, owner);
    }
    W2C_CALL(w2c_progressBarBlocksAb1)(0x64);
    put16(side, 0, (uint16_t)saved);
}

/* 1.02 623c:010b (initialize_city_assignments): gives each computer side a start city and shares the cities out.
   Runs the front-end steps 22bf:07a5, 8065:137e, locks the shared AI block (5db9:05e6), builds the neighbours
   (buildCityNeighbours), unlocks it and runs 8065:1452, 22bf:0757. Then for sides 7 down to 0 that are active
   (words at 0x168:0x137): a side with level word (0xd0) 0 is human, any other plays; its start point is the side's
   point at 0x185 + 0x14 * side (+4, +6) and the city there (828e:044a) gets that side in its region byte (+0x2f).
   With only human sides, every active side is entered and the one with the highest roll of 1d100 (the first
   highest, rolling 7 down) is dropped. From the highest playing side the cities are dealt round: each takes the city
   nearest its point (nearestRegionCity, region 15) and a roll of 1d10 - 1 above 4 moves its point to that city, else
   back to its start point; the next playing side follows, until no city is left. */
void w2c_allocateCityRegionsBlock(W2cRandom *r, uint8_t *side, const uint8_t *levels, const uint8_t *active,
                                  const uint8_t *sides, const uint8_t *pathReady, uint8_t **pathHandle,
                                  uint8_t **pathPointer, uint8_t *cities, uint8_t *terrain,
                                  const uint8_t *classes, uint8_t *ai)
{
    (void)r;
    int16_t humans = 0, computers = 0, playing[8], px[8], py[8], pick, cursor;
    int16_t best;

    W2C_CALL(w2c_frontEndStepBlocksAb1)();
    W2C_CALL(w2c_frontEndShowBlocksAb1)();
    W2C_CALL(w2c_lockSharedAiBlocksAb1)();
    w2c_buildCityNeighboursBlock(side, pathReady, pathHandle, pathPointer, cities, terrain, ai);
    w2c_unlockSharedBlock();
    W2C_CALL(w2c_frontEndSettingUpBlocksAb1)();
    W2C_CALL(w2c_frontEndDoneBlocksAb1)();
    for (int16_t i = 8; i-- > 0;) {
        playing[i] = 0;
        if (word16(active, (uint16_t)(i * 2)) == 0)
            continue;
        if (word16(levels, (uint16_t)(i * 2)) == 0) {
            humans++;
        } else {
            playing[i] = 1;
            computers++;
        }
        px[i] = (int16_t)word16(sides, (uint16_t)(i * 0x14 + 4));
        py[i] = (int16_t)word16(sides, (uint16_t)(i * 0x14 + 6));
        int16_t city = W2C_CALL(w2c_cityAtTileBlocks)(px[i], py[i]);
        if (city >= 0)
            cities[cityAt(city, 0x31)] = (uint8_t)i;
    }
    if (computers == 0 && humans != 0) {
        pick = -1;
        best = 0;
        for (int16_t i = 8; i-- > 0;) {
            if (word16(active, (uint16_t)(i * 2)) == 0)
                continue;
            playing[i] = 1;
            int16_t roll = W2C_ROLL(r, 1, 100, 0);
            if (pick == -1 || roll > best) {
                pick = i;
                best = roll;
            }
        }
        if (pick != -1)
            playing[pick] = 0;
    }
    cursor = -1;
    for (int16_t i = 8; i-- > 0;)
        if (playing[i] != 0) {
            cursor = i;
            break;
        }
    if (cursor == -1)
        return;
    for (;;) {
        int16_t city = w2c_nearestRegionCityBlock(px[cursor], py[cursor], 0xf, cities, terrain, classes);
        if (city < 0)
            break;
        cities[cityAt(city, 0x31)] = (uint8_t)cursor;
        if (W2C_ROLL(r, 1, 10, -1) > 4) {
            px[cursor] = (int16_t)word16(cities, cityAt(city, 2));
            py[cursor] = (int16_t)word16(cities, cityAt(city, 4));
        } else {
            px[cursor] = (int16_t)word16(sides, (uint16_t)(cursor * 0x14 + 4));
            py[cursor] = (int16_t)word16(sides, (uint16_t)(cursor * 0x14 + 6));
        }
        do {
            cursor = (int16_t)((cursor + 1) % 8);
        } while (playing[cursor] == 0);
    }
}

/* 1.02 623c:0dff (load_ai_data): reads the eight sides' AI blocks (0x42c bytes each, locked through 5db9:056c and
   unlocked after) and the shared block (0x4b0 bytes, far pointer ds:0x40ea after 5db9:05e6 locks it) from the open
   file `fd` with read (170b:006d), unlocks the shared block, then clears the stored paths (1555:0350). The
   far-pointer global is given as its four bytes (offset word, segment word). */
void w2c_readSavedOpponentsBlock(int16_t fd, const uint8_t *sharedPointer)
{
    for (int16_t side = 0; side < 8; side++) {
        uint32_t block = W2C_CALL(w2c_lockSideAiFarAb1)(side);
        W2C_CALL(w2c_readFileFarAb1)(fd, block, 0x42c);
        w2c_unlockSideBlock(side);
    }
    W2C_CALL(w2c_lockSharedAiBlocksAb1)();
    W2C_CALL(w2c_readFileFarAb1)(fd, (uint32_t)(word16(sharedPointer, 0) | (uint32_t)word16(sharedPointer, 2) << 16),
                                 0x4b0);
    w2c_unlockSharedBlock();
    W2C_CALL(w2c_clearStorePathsBlocksAb1)();
}
