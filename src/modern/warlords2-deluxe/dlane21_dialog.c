#include "dlane21_api.h"
#include "block_hooks.h"
#include "dlane21_calls.h"
#include <string.h>

/* DOS records use little-endian, often unaligned fields. */
#define W(p, off) (*(uint16_t *)(void *)(&(p)[off]))
#define S(p, off) ((int16_t)W(p, off))
#define D(p, off) (*(uint32_t *)(void *)(&(p)[off]))
#define LO(x) ((uint16_t)(x))
#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#include "dlane7_api.h"

/* 8094:0000  One network or two local catalogs. Sort by name, write ten bytes per entry or delete empty output. */
void w2d_rebuildSaveIndex(uint8_t *remote, int16_t *count, uint16_t *pageId, uint32_t *workspace, uint32_t *buffer, uint16_t *calls)
{
    uint8_t *storage = w2c_blockAlloc(32768);
    *pageId = w2d_l21_getPage(calls, 1);
    *workspace = *buffer;
    if (!*workspace)
        return;
    for (int dir = *remote ? 0 : 1; dir < (*remote ? 1 : 3); ++dir) {
        uint16_t source = dir == 0 ? 0x166e : dir == 1 ? 0x169c : 0x16c7;
        uint16_t output = dir == 0 ? 0x1678 : dir == 1 ? 0x16a3 : 0x16ce;
        *count = 0;
        w2d_l21_scanNames(calls, 2, source, 0x4573);
        *count = (int16_t)calls[60];
        w2d_l21_sortNames(calls, 3, 0, 0, LO(*count - 1), *count ? 0 : 0xffff, 0x3e, 0x438c, 0x43, 0x438c);
        if (*count) {
            uint16_t file = w2d_l21_createIndex(calls, 4, output, 0x4573, 0x8302);
            w2d_l21_mapPage(calls, 5, *pageId);
            w2d_l21_writeData(calls, 6, file, LO(*workspace), HI(*workspace), LO(*count * 10));
            w2d_l21_closeIndex(calls, 7, file);
        } else {
            w2d_l21_deleteIndex(calls, 8, dir == 0 ? 0x168a : dir == 1 ? 0x16b5 : 0x16dd, 0x4573);
        }
    }
    w2d_l21_releasePage(calls, 9, *pageId);
        w2c_blockFree(storage);
}

/* 8094:01bf  Sage4.1/file.cpp:423 and :434 search family. Exclude volume labels and directories. Limit accepted entries to 1249. */
int16_t w2d_scanSaveDirectory(uint32_t folder, uint16_t *calls)
{
    int16_t ordinal = 1;
    if ((int16_t)w2d_l21_findFirst(calls, 1, 16))
        return ordinal;
    do {
        uint8_t flags = (uint8_t)calls[60];
        if (flags & 8)
            continue;
        w2d_l21_lowerName(calls, 2);
        uint16_t prefix = calls[61];
        if (prefix == 46 || prefix == 0x2e2e || (flags & 16))
            continue;
        w2d_l21_splitPath(calls, 3);
        if (w2d_l21_compareExt(calls, 4))
            continue;
        w2d_l21_joinPath(calls, 5, 0x16f5, 0x4573, LO(folder), HI(folder));
        if (w2d_l21_fileExists(calls, 6, 0x99ee, 0x4573)) {
            w2d_l21_addName(calls, 7);
            ++ordinal;
        }
    } while (!w2d_l21_findNext(calls, 8) && ordinal < 1250);
    return ordinal;
}

/* 8094:02de  Truncate at space, backslash or dot. Uppercase the initial and append a padded ten-byte name. */
void w2d_addSaveName(uint8_t *name, uint8_t *names, int16_t *count, uint16_t *handle, uint16_t *calls)
{
    for (int i = 0; i < 12; ++i) {
        if (name[i] == ' ' || name[i] == 92 || name[i] == '.') {
            name[i] = 0;
            break;
        }
    }
    if (name[0] >= 'a' && name[0] <= 'z')
        name[0] -= 32;
    w2d_l21_mapPage(calls, 1, *handle);
    uint8_t *entry = &names[10 * *count];
    memset(entry, 0, 10);
    strcpy((char *)entry, (char *)name);
    ++*count;
}

/* 8094:038a  Swap two ten-byte entries after mapping the index page. */
void w2d_swapSaveNames(int16_t first, int16_t second, uint8_t *names, uint16_t *handle, uint16_t *calls)
{
    w2d_l21_mapPage(calls, 1, *handle);
    uint8_t *a = &names[first * 10], *b = &names[second * 10];
    uint8_t tmp[10];
    memcpy(tmp, a, 10);
    memmove(a, b, 10);
    memcpy(b, tmp, 10);
}

/* 8094:03fe  Map the index page and subtract the first differing ASCII uppercase values. */
int16_t w2d_compareSaveNames(int16_t first, int16_t second, uint8_t *names, uint16_t *handle, uint16_t *calls)
{
    w2d_l21_mapPage(calls, 1, *handle);
    uint8_t *a = &names[first * 10], *b = &names[second * 10];
    for (;;) {
        int x = *a++, y = *b++;
        if (!x)
            return (int16_t)-y;
        if (x >= 'a' && x <= 'z')
            x -= 32;
        if (y >= 'a' && y <= 'z')
            y -= 32;
        if (x != y)
            return (int16_t)(x - y);
    }
}

/* 8094:0448  Pick network, secondary or primary index and open read-only. Read ten-byte entries until the requested ordinal. */
uint8_t w2d_fetchSaveName(int16_t ordinal, uint32_t dest, int16_t mode, uint8_t *remote, uint16_t *calls)
{
    uint16_t name = *remote ? 0x16fa : (mode ? 0x170c : 0x171b);
    w2d_l21_format(calls, 1, name, 0x4573);
    uint16_t file = w2d_l21_openIndex(calls, 2, 0x8001);
    if (file == 0xffff)
        return 0;
    for (int i = 0; i < ordinal; ++i) {
        if (!w2d_l21_readName(calls, 3, file, LO(dest), HI(dest), 10)) {
            w2d_l21_closeIndex(calls, 4, file);
            return 0;
        }
    }
    w2d_l21_closeIndex(calls, 4, file);
    return 1;
}

/* 8094:04d9  Pick network, secondary or primary index and open read-only. */
int16_t w2d_openSaveIndex(int16_t mode, uint8_t *remote, uint16_t *calls)
{
    uint16_t name = *remote ? 0x172d : (mode ? 0x173f : 0x174e);
    w2d_l21_format(calls, 1, name, 0x4573);
    return (int16_t)w2d_l21_openIndex(calls, 2, 0x8001);
}

/* 8094:052a  Return a Boolean for the ten-byte read. */
int16_t w2d_readSaveIndexRecord(uint16_t file, uint32_t dest, uint16_t *calls)
{
    return w2d_l21_readName(calls, 1, file, LO(dest), HI(dest), 10) != 0;
}
