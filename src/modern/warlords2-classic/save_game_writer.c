#include "save_game_writer.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

enum { GAME_NAMES = 10, NAME_BYTES = 15 };

/* Copies a whole data file into the saved game, its length in front. */
static void embed(int16_t to, int16_t group, uint8_t *work)
{
    int16_t from = W2C_CALL(w2c_l4Open)(W2C_CALL(w2c_l4FileText)(group, 0), 2);
    uint32_t length = W2C_CALL(w2c_l4FileLength)(from);
    uint32_t buffer = W2C_CALL(w2c_l4Alloc)((int16_t)length);
    W2C_CALL(w2c_l4ReadFar)(from, buffer, (uint16_t)length);
    l4_putLong(work, 0, length);
    W2C_CALL(w2c_l4Write)(to, work, 4);
    W2C_CALL(w2c_l4WriteFar)(to, buffer, (uint16_t)length);
    W2C_CALL(w2c_l4Close)(from);
    W2C_CALL(w2c_l4Free)(buffer);
}

void w2c_saveGameToSlotOrFile(uint32_t name, int16_t to_file, uint32_t path, const uint8_t *slots, uint8_t *games,
    const uint8_t *record, const uint8_t *scenario, const uint8_t *armies, const uint8_t *overlay, uint8_t *seen,
    uint8_t *work)
{
    int16_t slot = l4_word(slots, 0);
    if (name) {
        W2C_CALL(w2c_l4StrCopy)(games + GAME_NAMES + NAME_BYTES * slot, name);
        games[slot] = 1;
        W2C_CALL(w2c_l4WriteGameNames)();
    }
    if (to_file) W2C_CALL(w2c_l4StrCopy)(work, path);
    else W2C_CALL(w2c_l4FormatText)(work, W2C_CALL(w2c_l4FileText)(0x1c, slot));
    W2C_CALL(w2c_l4MouseHide)();
    int16_t file = W2C_CALL(w2c_l4OpenPath)(work, 9);
    if (file >= 0) {
        W2C_CALL(w2c_l4Write)(file, record, 84);
        W2C_CALL(w2c_l4Write)(file, scenario, 12001);
        W2C_CALL(w2c_l4Write)(file, armies, 0xde70);
        W2C_CALL(w2c_l4Write)(file, overlay, 0x4440);
        uint32_t layer = W2C_CALL(w2c_l4MemLock)(l4_long(seen, 4));
        l4_putLong(seen, 0, layer);
        W2C_CALL(w2c_l4WriteFar)(file, layer, 0x4440);
        W2C_CALL(w2c_l4MemUnlock)(l4_long(seen, 4));
        embed(file, 0x1d, work);
        if (l4_word(scenario, 0x120)) {
            embed(file, 0x22, work);
            embed(file, 0x23, work);
        }
        embed(file, 6, work);
        if (!to_file) W2C_CALL(w2c_l4SaveComputers)(file);
        W2C_CALL(w2c_l4Close)(file);
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 32);
}

void w2c_copySaveCompanionFile(uint32_t source, uint32_t target)
{
    int16_t from = W2C_CALL(w2c_l4Open)(source, 2);
    if (from < 0) return;
    int16_t to = W2C_CALL(w2c_l4Open)(target, 9);
    if (to < 0) {
        W2C_CALL(w2c_l4Close)(from);
        return;
    }
    int32_t left = (int32_t)W2C_CALL(w2c_l4FileLengthLong)(from);
    uint32_t buffer = W2C_CALL(w2c_l4Alloc)(30000);
    while (left > 0) {
        int32_t piece = left < 30000 ? left : 30000;
        W2C_CALL(w2c_l4ReadAt)(from, buffer, 30000);
        W2C_CALL(w2c_l4WriteAt)(to, buffer, (int16_t)piece);
        left -= piece;
    }
    W2C_CALL(w2c_l4Close)(from);
    W2C_CALL(w2c_l4Close)(to);
    W2C_CALL(w2c_l4Free)(buffer);
}

int16_t w2c_countUsedSavedMaps(const uint8_t *used)
{
    int16_t count = 0;
    for (int i = 0; i < 10; ++i) count += used[i] != 0;
    return count;
}

void w2c_writeSlotNames(int16_t group, const uint8_t *table, uint8_t *work)
{
    int16_t file = W2C_CALL(w2c_l4Open)(W2C_CALL(w2c_l4FileText)(group, 0), 1);
    for (int i = 0; i < 10; ++i) {
        char name[NAME_BYTES + 1];
        snprintf(name, sizeof name, "%s", (const char *)table + GAME_NAMES + NAME_BYTES * i);
        for (char *p = name; *p; ++p)
            if (*p == ' ') *p = '_';
        int length = (int)strlen(name);
        int line = snprintf((char *)work, 0x50, "%1d%02d%s\n\r", (int8_t)table[i], length + 1, name);
        W2C_CALL(w2c_l4Write)(file, work, (uint16_t)line);
    }
    W2C_CALL(w2c_l4Close)(file);
    memset(work, 0, 0x50);
}

void w2c_writeSavedGameNames(const uint8_t *games, uint8_t *work)
{
    w2c_writeSlotNames(4, games, work);
}
