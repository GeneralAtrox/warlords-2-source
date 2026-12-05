#include "pilot_x1.h"

#include "path_cache.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 1555:1868 (set_move_data): fills the 16-byte move record from the selected leader's army record (far
   pointer ds:0x5e62): +0 = army word 0 (x), +2 = army word 2 (y), +4 = army word 0x12, +6 = army word 0x14,
   +8 = word ds:0x5dfa, +0xa = word ds:0x5dfc, +0xc = the far path pointer argument (a dword). modeWords is the
   block at ds:0x5dfa (its words at +0 and +2). */
void w2c_setMoveDataBlock(uint8_t *move, uint32_t path, const uint8_t *army, const uint8_t *modeWords)
{
    put16(move, 0, word16(army, 0));
    put16(move, 2, word16(army, 2));
    put16(move, 4, word16(army, 0x12));
    put16(move, 6, word16(army, 0x14));
    put16(move, 0xc, (uint16_t)path);
    put16(move, 0xe, (uint16_t)(path >> 16));
    put16(move, 0xa, word16(modeWords, 2));
    put16(move, 8, word16(modeWords, 0));
}

/* 1.02 1555:19e4 (terrain_cost): the cost of stepping onto tile (x, y). The tile byte is table[x * 0x9c + y]
   (the map at ds:0x3f76); its low three bits are the base cost. *stop non-zero returns 0x80 at once. Move mode
   (word +0xa) 2: tile flag 8 without 0x10 costs 2, else the cost is capped at 2 (0 counts as 2). Mode 1: unless
   flag 0x10, *stop becomes 1 when (flag 8) differs from (seaBonus != 0); then a cost above 2 drops to 2 when
   move flag word +8 bit 1 meets tile flag 0x20 or bit 2 meets tile flag 0x40. Other modes: the base cost. */
int16_t w2c_terrainCostBlock(const uint8_t *move, int16_t x, int16_t y, int16_t seaBonus, int16_t *stop,
                             const uint8_t *table)
{
    uint16_t tile = table[(uint16_t)((uint16_t)(x * 0x9c) + (uint16_t)y)];
    int16_t cost = (int16_t)(tile & 7);
    uint16_t mode = word16(move, 0xa), flags = word16(move, 8);

    if (*stop != 0)
        return 0x80;
    if (mode == 2) {
        if ((tile & 8) && !(tile & 0x10))
            return 2;
        int16_t t = cost ? cost : 2;
        return t > 2 ? 2 : t;
    }
    if (mode == 1) {
        if (!(tile & 0x10) && (((tile & 8) != 0) != (seaBonus != 0)))
            *stop = 1;
        if (flags != 0 && cost > 2) {
            if (((flags & 1) && (tile & 0x20)) || ((flags & 2) && (tile & 0x40)))
                cost = 2;
        }
    }
    return cost;
}

/* 1.02 1555:18be (generate_costing): walks the path of the move record (far pointer at +0xc, direction bytes
   ended by 0xff, at most 100) from the record's (x, y), locking the handles ds:0x3f86 (-> ds:0x3f7a) and ds:0x3f82
   (-> ds:0x3f76, the terrain map). Each step moves one tile (lordsCurmv0, stops when it fails) and adds
   terrain_cost (stop flag starts 0, sea bonus is move flag word +8 & 8) to a running total. If costs is not
   null the first 100 bytes are 0xff and byte i becomes min(total, 255). Returns how many steps had a total not
   above the budget. */
int16_t w2c_generateCostingBlock(const uint8_t *move, int16_t budget, uint8_t *costs, const uint8_t *path,
                                 uint8_t **costHandle, uint8_t **costPointer, uint8_t **mapHandle,
                                 uint8_t **mapPointer)
{
    W2cPoint pos = {(int16_t)word16(move, 0), (int16_t)word16(move, 2)};
    int16_t within = 0, total = 0, stop = 0;
    int16_t seaBonus = (int16_t)(word16(move, 8) & 8);

    if (costs != NULL) {
        for (int i = 0; i < 100; i++)
            costs[i] = 0xff;
    }
    *costPointer = *costHandle;
    *mapPointer = *mapHandle;
    for (int16_t i = 0; path[i] != 0xff;) {
        if (!w2c_lordsCurmv0(&pos, path[i]))
            break;
        total = (int16_t)(total + w2c_terrainCostBlock(move, pos.x, pos.y, seaBonus, &stop, *mapPointer));
        if (costs != NULL && i < 100)
            costs[i] = total < 0xff ? (uint8_t)total : 0xff;
        if (total <= budget)
            within++;
        if (++i >= 100)
            break;
    }
    return within;
}

/* 1.02 1b62:007d (armies_at_tile): clears the eight far-pointer slots at ds:0x5e1e (offset word, segment
   word), then scans the army records (22 bytes from 2e1d:0x8880, count word 3c04:0x181) from the last one down.
   An army at (x, y) goes into the next slot (up to 8; *outCount counts them) and the one with the highest
   typeTable (3c04:0x60b, rows of 0x1d) value for [its type byte +5 (0xf -> 8)][the byte +4 of the best so far]
   becomes the best. Returns the best as a far pointer (segment << 16 | offset), or 0. */
uint32_t w2c_armiesAtTileBlock(int16_t x, int16_t y, int16_t *outCount, uint8_t *list, const uint8_t *armyCount,
                               const uint8_t *armies, const uint8_t *typeTable, uint16_t armySegment)
{
    const uint8_t *best = NULL;
    uint16_t bestOffset = 0;
    int16_t bestValue = 0;

    *outCount = 0;
    for (int i = 7; i >= 0; i--) {
        put16(list, (uint16_t)(i * 4), 0);
        put16(list, (uint16_t)(i * 4 + 2), 0);
    }
    for (int16_t k = (int16_t)(word16(armyCount, 0) - 1); k >= 0; k--) {
        const uint8_t *a = armies + (uint16_t)(k * 0x16);
        uint16_t offset = (uint16_t)(k * 0x16 + 0x8880);

        if (word16(a, 0) != (uint16_t)x || word16(a, 2) != (uint16_t)y || *outCount >= 8)
            continue;
        put16(list, (uint16_t)(*outCount * 4), offset);
        put16(list, (uint16_t)(*outCount * 4 + 2), armySegment);
        int16_t type = (int8_t)a[5];
        if (type == 0xf)
            type = 8;
        if (best == NULL ||
            (int8_t)typeTable[(uint16_t)(type * 0x1d + (int8_t)best[4])] > bestValue) {
            best = a;
            bestOffset = offset;
            bestValue = (int8_t)typeTable[(uint16_t)(type * 0x1d + (int8_t)a[4])];
        }
        ++*outCount;
    }
    return best ? ((uint32_t)armySegment << 16) | bestOffset : 0;
}

/* 1.02 1b62:0cde (find_available_army_group_id): the lowest group id from 1 to 254 that no army of the current
   side (3c04:0x110 against the owner byte +5, signed) with x (word +0) not negative has in its group byte
   +0x11. The original's usage array (words, ids 2..254 cleared) is a stack local and word 1 is never cleared: it
   keeps whatever the stack held there, which in a run of this function alone is what the previous call left.
   slotOne models that word (it starts 0 and, once an army of group 1 is seen, stays 1). */
int16_t w2c_freeArmyGroupIdBlock(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies)
{
    static uint16_t slotOne;
    uint16_t used[256] = {0};

    used[1] = slotOne;

    for (int16_t k = (int16_t)(word16(armyCount, 0) - 1); k >= 0; k--) {
        const uint8_t *a = armies + (uint16_t)(k * 0x16);

        if ((int16_t)(int8_t)a[5] == (int16_t)word16(side, 0) && (int16_t)word16(a, 0) >= 0)
            used[a[0x11]] = 1;
    }
    slotOne = used[1];
    for (int16_t id = 1; id < 255; id++) {
        if (used[id] == 0)
            return id;
    }
    return 0;
}

/* 1.02 1c8c:0963 (project_route): expands the direction bytes at path (ended by 0xff, at most 200) from (x, y)
   with the direction table at ds:0x2b4c (x deltas as words; the y deltas are 0x10 bytes further, at 0x2b5c).
   Each step's point goes to route words at ds:0x6475 + 4 * step (x, y); at the end ds:0x2ea8 = 0, ds:0x2ea6 =
   the step count and ds:0x6471 / 0x6473 = the final point. route is the block from ds:0x6471, count the
   block from ds:0x2ea6. */
void w2c_projectRouteBlock(int16_t x, int16_t y, const uint8_t *path, const uint8_t *dirs, uint8_t *count,
                           uint8_t *route)
{
    int16_t n = 0;

    while (n < 200 && path[n] != 0xff) {
        x = (int16_t)(x + (int16_t)word16(dirs, (uint16_t)(path[n] * 2)));
        y = (int16_t)(y + (int16_t)word16(dirs, (uint16_t)(0x10 + path[n] * 2)));
        put16(route, (uint16_t)(4 + n * 4), (uint16_t)x);
        put16(route, (uint16_t)(6 + n * 4), (uint16_t)y);
        n++;
    }
    put16(count, 2, 0);
    put16(count, 0, (uint16_t)n);
    put16(route, 0, (uint16_t)x);
    put16(route, 2, (uint16_t)y);
}

/* 1.02 66d4:08b4 (count_hero_flight_items): lists the hero's carried items (796c:03d9, mode 2) and counts those
   whose type byte (+0x1d of the 0x1d-byte item record at 3c04:0xce0) is 5. itemCount is ds:0x482e, itemIds the
   word list at ds:0x4bfc. */
int16_t w2c_heroFlightItemsBlock(uint8_t *hero, const uint8_t *itemCount, const uint8_t *itemIds,
                                 const uint8_t *items)
{
    int16_t count = 0;

    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    for (int16_t j = 0; j < (int16_t)word16(itemCount, 0); j++) {
        const uint8_t *item = items + (uint16_t)(word16(itemIds, (uint16_t)(j * 2)) * 0x1d);
        if (item[0x1d] == 5)
            count++;
    }
    return count;
}
