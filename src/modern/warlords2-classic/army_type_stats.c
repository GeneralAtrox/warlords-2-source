/* Lane 2: army type table rebuild (7087:1128, 138f, 142c, 14f4). */
#include <string.h>

#include "army_type_stats.h"
#include "block_hooks.h"
#include "in_game_lanes.h"

#ifdef W2C_COMPARE
/* Callees of armytype_lock run as the original (names are this file's own; the checker points them at the
   original code). Argument words as the original pushes them. */
W2C_CALLEE_HOOK(uint32_t, w2c_getFileStringArmyType, (int16_t group, int16_t index))         /* 7ecb:0505 */
W2C_CALLEE_HOOK(int16_t, w2c_sprintfCountArmyType, (uint8_t *buffer, uint32_t format, int16_t count)) /* 1000:4944 */
W2C_CALLEE_HOOK(int16_t, w2c_openArmyType, (const uint8_t *path, int16_t mode))              /* 170b:0006 */
W2C_CALLEE_HOOK(int16_t, w2c_filelengthArmyType, (int16_t fd))                               /* 170b:00a9 */
W2C_CALLEE_HOOK(int16_t, w2c_readArmyType, (int16_t fd, uint8_t *buffer, uint16_t count))    /* 170b:006d */
W2C_CALLEE_HOOK(int16_t, w2c_closeArmyType, (int16_t fd))                                    /* 170b:003a */
#endif

static int16_t word16(const uint8_t *row, unsigned at)
{
    return (int16_t)(row[at] | row[at + 1] << 8);
}

int16_t w2c_armyTypeFindRow(const uint8_t *table, int16_t type)
{
    int16_t row = 0;
    while (row < W2C_ARMY_TYPE_ROWS && word16(table + row * W2C_ARMY_TYPE_ROW_BYTES, 0) != type)
        row++;
    return row;
}

/* 7087:138f. Row fields: +0x18 p2, +0x16 p3, +0x1a p4, +0x1e p5, +0x1c p6, written in the original's order. */
static int16_t statsAndPrice(const uint8_t *table, int16_t type, int16_t *p2, int16_t *p3, int16_t *p4,
                             int16_t *p5, int16_t *p6)
{
    int16_t found = w2c_armyTypeFindRow(table, type);
    if (found < W2C_ARMY_TYPE_ROWS) {
        const uint8_t *row = table + found * W2C_ARMY_TYPE_ROW_BYTES;
        *p5 = word16(row, 0x1e);
        *p2 = word16(row, 0x18);
        *p3 = word16(row, 0x16);
        *p4 = word16(row, 0x1a);
        *p6 = word16(row, 0x1c);
    }
    return found;
}

/* 7087:142c. Row fields: +0x18 p2, +0x16 p3, +0x1a p4, +0x1c p5. */
static void stats(const uint8_t *table, int16_t type, int16_t *p2, int16_t *p3, int16_t *p4, int16_t *p5)
{
    int16_t found = w2c_armyTypeFindRow(table, type);
    if (found < W2C_ARMY_TYPE_ROWS) {
        const uint8_t *row = table + found * W2C_ARMY_TYPE_ROW_BYTES;
        *p2 = word16(row, 0x18);
        *p3 = word16(row, 0x16);
        *p4 = word16(row, 0x1a);
        *p5 = word16(row, 0x1c);
    }
}

int16_t w2c_getArmyTypeStatsAndPriceBlock(int16_t type, int16_t *p2, int16_t *p3, int16_t *p4, int16_t *p5,
                                          int16_t *p6, uint8_t **handle, uint8_t **pointer)
{
    *pointer = *handle; /* armytype_lock on a loaded table is mem_lock; armytype_unlock has no effect */
    return statsAndPrice(*pointer, type, p2, p3, p4, p5, p6);
}

void w2c_getArmyTypeStatsBlock(int16_t type, int16_t *p2, int16_t *p3, int16_t *p4, int16_t *p5,
                               uint8_t **handle, uint8_t **pointer)
{
    *pointer = *handle;
    stats(*pointer, type, p2, p3, p4, p5);
}

/* 7087:14f4: copies the name (a string at row +2) of the type to the buffer ds:0x4468 and returns its address;
   the buffer is left alone when no row matches. */
uint16_t w2c_getArmyTypeNameBlock(int16_t type, uint8_t *nameBuffer, uint8_t **handle, uint8_t **pointer)
{
    *pointer = *handle;
    int16_t found = w2c_armyTypeFindRow(*pointer, type);
    if (found < W2C_ARMY_TYPE_ROWS)
        strcpy((char *)nameBuffer, (const char *)*pointer + found * W2C_ARMY_TYPE_ROW_BYTES + 2);
    return 0x4468;
}

#ifdef W2C_COMPARE
/* 7087:1128. The first call reads the table file: its path is the FILE.DAT string (group 0x15, index ds:0x26c4)
   formatted with the terrain number (abs:3c04:0x161) into ds:0x5c38; the block is as long as the file and gets
   the first 0x706 bytes. */
void w2c_lockArmyTypeTableBlock(uint8_t **handle, uint8_t **pointer, uint8_t *pathBuffer, const uint8_t *terrain,
                                const uint8_t *fileIndex)
{
    if (*handle == NULL) {
        uint32_t format = W2C_CALL(w2c_getFileStringArmyType)(0x15, word16(fileIndex, 0));
        W2C_CALL(w2c_sprintfCountArmyType)(pathBuffer, format, word16(terrain, 0));
        int16_t fd = W2C_CALL(w2c_openArmyType)(pathBuffer, 2);
        int16_t length = W2C_CALL(w2c_filelengthArmyType)(fd);
        *handle = w2c_blockAlloc((uint32_t)(int32_t)length);
        *pointer = *handle;
        W2C_CALL(w2c_readArmyType)(fd, *pointer, 0x706);
        W2C_CALL(w2c_closeArmyType)(fd);
    }
    *pointer = *handle;
}
#endif

/* Entry points of in_game_lanes.h: the game keeps the table resident (w2c_game.types, read with the scenario by
   the game screen), so locking has nothing to load and the lookups read it directly. */
static const uint8_t *tableOverride;

void w2c_setArmyTypeTable(const uint8_t *table)
{
    tableOverride = table;
}

#ifdef W2C_LANE2_IMPL
#ifndef W2C_COMPARE
#include "game_world.h"
#endif

static char entryName[W2C_ARMY_TYPE_ROW_BYTES + 2];

static const uint8_t *liveTable(void)
{
    if (tableOverride)
        return tableOverride;
#ifndef W2C_COMPARE
    return w2c_game.types;
#else
    return NULL;
#endif
}

void w2c_lockArmyTypeTable(void)
{
}

int16_t w2c_getArmyTypeStatsAndPrice(int16_t type_id, int16_t *turns, int16_t *cost, int16_t *str, int16_t *moves,
                                     int16_t *price)
{
    const uint8_t *table = liveTable();
    return table ? statsAndPrice(table, type_id, turns, cost, str, moves, price) : W2C_ARMY_TYPE_ROWS;
}

void w2c_getArmyTypeStats(int16_t type_id, int16_t *turns, int16_t *cost, int16_t *str, int16_t *moves)
{
    const uint8_t *table = liveTable();
    if (table)
        stats(table, type_id, turns, cost, str, moves);
}

const char *w2c_getArmyTypeName(int16_t type_id)
{
    const uint8_t *table = liveTable();
    int16_t found = table ? w2c_armyTypeFindRow(table, type_id) : W2C_ARMY_TYPE_ROWS;
    if (found < W2C_ARMY_TYPE_ROWS) {
        memcpy(entryName, table + found * W2C_ARMY_TYPE_ROW_BYTES + 2, W2C_ARMY_TYPE_ROW_BYTES - 2);
        entryName[W2C_ARMY_TYPE_ROW_BYTES - 2] = '\0';
    }
    return entryName;
}
#endif
