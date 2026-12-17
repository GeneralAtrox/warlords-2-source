#include "dlane10_setup.h"

#include <string.h>

enum { RECORD_BYTES = 84 };

void w2d_rebuildScenarioIndex(uint8_t **scratch, uint32_t *frame, int16_t *count,
                              uint32_t *times)
{
    times[1] = times[0] = 0;
    *scratch = w2c_blockAlloc(0x10000);
    *frame = *scratch ? 0xf0000000u : 0;
    if (!*frame) return;
    *count = 0;
    W2D_CALL(w2d_l10_scan)(L10_DS(0x17fd));
    W2D_CALL(w2d_l10_sort)(0, (int16_t)(*count - 1), 0x43910043, 0x43910048);
    if (*count) {
        int16_t fd = W2D_CALL(w2d_l10_openNamed)(L10_DS(0x1807), 0x8302);
        W2D_CALL(w2d_l10_writeBank)(fd, *frame, (uint16_t)(*count * RECORD_BYTES));
        W2D_CALL(w2d_l10_closeFile)(fd);
    } else {
        W2D_CALL(w2d_l10_deleteFile)(L10_DS(0x181b));
    }
    w2c_blockFree(*scratch);
    W2D_CALL(w2d_l10_mergeScenario)(times + 1, times);
}

int16_t w2d_scanScenarioDir(uint8_t *base, uint8_t *pattern, uint8_t *find, uint8_t *path)
{
    int16_t count = 1;
    uint8_t *name = find + 30;
    size_t n = strlen((const char *)base);
    memcpy(pattern, base, n);
    memcpy(pattern + n, "*.*", 4);
    if (W2D_CALL(w2d_l10_findFirst)(pattern, 16, find)) return count;
    do {
        if (find[21] & 8) continue;
        W2D_CALL(w2d_l10_upperName)(name);
        if (name[0] == '.' && (name[1] == 0 || name[1] == '.')) continue;
        if (!W2D_CALL(w2d_l10_compareData)(name, L10_DS(0x1833)) || !(find[21] & 16)) continue;
        W2D_CALL(w2d_l10_formatFolder)(path, L10_DS(0x1838), name);
        if (W2D_CALL(w2d_l10_exists)(path)) {
            W2D_CALL(w2d_l10_appendScenario)(path);
            count++;
        }
    } while (!W2D_CALL(w2d_l10_findNext)(find) && count < 625);
    return count;
}

static uint8_t *scenario_row(uint8_t *records, int32_t index)
{
    return records + (uint16_t)((uint32_t)index * RECORD_BYTES);
}

void w2d_appendScenarioRow(uint8_t *path, uint8_t *records, int16_t *count)
{
    int16_t fd = W2D_CALL(w2d_l10_openFile)(path, 0x8001);
    if (fd >= 0) {
        uint8_t *record = scenario_row(records, *count);
        uint16_t bytes = (uint16_t)W2D_CALL(w2d_l10_lengthFile)(fd);
        W2D_CALL(w2d_l10_readFile)(fd, record, bytes);
        W2D_CALL(w2d_l10_closeFile)(fd);
        ++*count;
    }
}

void w2d_swapScenarioRows(int32_t left, int32_t right, uint8_t *records)
{
    uint8_t temp[RECORD_BYTES];
    uint8_t *a = scenario_row(records, left);
    uint8_t *b = scenario_row(records, right);
    memcpy(temp, a, sizeof temp);
    memmove(a, b, sizeof temp);
    memcpy(b, temp, sizeof temp);
}

static void row_title(uint8_t *dest, const uint8_t *src)
{
    int n = 0;
    while (n < 20 && src[n]) {
        dest[n] = src[n];
        ++n;
    }
    memset(dest + n, 0, 21 - n);
}

int16_t w2d_compareScenarioRows(int32_t left, int32_t right, uint8_t *records,
                                uint8_t *leftName, uint8_t *rightName)
{
    row_title(leftName, scenario_row(records, left));
    row_title(rightName, scenario_row(records, right));
    return W2D_CALL(w2d_l10_compareNames)(leftName, rightName);
}
