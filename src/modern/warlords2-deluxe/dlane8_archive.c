#include "dlane8_ui.h"

static uint32_t resLong(const uint8_t *p)
{
    uint32_t value;
    memcpy(&value, p, 4);
    return value;
}

static void resStore(uint8_t *p, uint32_t value)
{
    memcpy(p, &value, 4);
}

static uint32_t resAdd(uint32_t address, int offset)
{
    return (address & 0xffff0000u) | (uint16_t)((uint16_t)address + offset);
}

static int resEnd(uint8_t *dir, int group)
{
    return group + 1 == (int8_t)dir[6] ? lane8Word(dir + 4) : lane8Word(dir + 54 + group * 2);
}

int16_t w2d_closeResources(uint32_t base, uint32_t *directory, uint32_t *cache, int16_t *current, uint8_t *window)
{
    uint8_t *dir = lane8Address(window, base, *directory);
    int i;
    for (i = 0; i < lane8Word(dir + 4); ++i) {
        uint8_t *record = dir + (uint16_t)lane8Word(dir + 100 + i * 12);
        if (record[80] && record[81] == 1) W2D_CALL(w2d_l8_release)(resLong(record + 90));
    }
    if (*directory) W2D_CALL(w2d_l8_release)(*directory);
    if (*cache) W2D_CALL(w2d_l8_release)(*cache);
    *current = -1;
    return 0;
}

int16_t w2d_cacheResource(uint8_t *name, uint32_t base, uint32_t *directory, uint32_t *cache, int16_t *current, uint8_t *window, uint8_t *archive, uint16_t *header, uint32_t headerAddress)
{
    int16_t file;
    if (*current > 0) {
        uint8_t *dir = lane8Address(window, base, *directory);
        uint16_t off = (uint16_t)lane8Word(dir + 100 + *current * 12);
        dir[off + 80] = 0;
    }
    file = W2D_CALL(w2d_l8_archive)(archive);
    if (!file || W2D_CALL(w2d_l8_member)(name, file) < 0) return 8;
    W2D_CALL(w2d_l8_archiveRead)(headerAddress, 12, file);
    W2D_CALL(w2d_l8_archiveRead)(*cache, header[4], file);
    W2D_CALL(w2d_l8_archiveClose)(file);
    return 0;
}

int16_t w2d_findResource(int16_t kind, int16_t id, uint8_t *out, uint32_t base, uint32_t *directory, uint32_t *cache, int16_t *current, int16_t *variant, uint8_t *window, uint32_t *last, uint32_t *local)
{
    uint8_t *dir = lane8Address(window, base, *directory);
    int16_t found = 0;
    int group, i, j;
    if (kind == 2 && *variant > 0) kind = (int16_t)(*variant + 23);
    for (group = 0; group < (int8_t)dir[6]; ++group) {
        int end;
        if (lane8Word(dir + 8 + 2 * group) != kind) continue;
        end = resEnd(dir, group);
        for (i = lane8Word(dir + 52 + 2 * group); i < end; ++i) {
            uint8_t *entry = dir + 96 + i * 12;
            uint8_t *record, *table;
            uint32_t address;
            int direct = kind == 9 || kind == 16;
            if (direct && lane8Word(entry + 2) != id) continue;
            record = dir + (uint16_t)lane8Word(entry + 4);
            if (!record[80]) {
                if (W2D_CALL(w2d_l8_cache)(record)) goto done;
                address = *cache;
                *current = (int16_t)i;
            } else address = resLong(record + 90);
            if (direct) {
                local[0] = resAdd(address, 108);
                local[1] = resLong(record + 84) - 108u;
                found = 1;
                goto done;
            }
            table = lane8Address(window, base, address);
            for (j = 0; j < lane8Word(table + 4); ++j) {
                uint8_t *item = table + 96 + 12 * j;
                if (lane8Word(item + 2) != id) continue;
                local[0] = resAdd(address, lane8Word(item + 4));
                local[1] = resLong(item + 8);
                found = 1;
                goto done;
            }
        }
    }
    done:
    last[0] = local[0];
    last[1] = local[1];
    if (found && out) {
        uint8_t *source = lane8Address(window, base, local[0]);
        int32_t k;
        for (k = 0; k < (int32_t)local[1]; ++k) out[k] = source[k];
    }
    return found;
}

int16_t w2d_findVariantBitmap(int16_t id, uint8_t *out, uint32_t base, uint32_t *directory, int16_t *variant, uint8_t *window)
{
    uint8_t *dir = lane8Address(window, base, *directory);
    int group, i, j;
    if (!id) return 0;
    for (group = 0; group < (int8_t)dir[6]; ++group) {
        int16_t type = lane8Word(dir + 8 + group * 2);
        int end;
        if (!((type == 2 && *variant == 0) || (type == 24 && *variant == 1) ||
              (type == 25 && *variant == 2) || (type == 26 && *variant == 3))) continue;
        end = resEnd(dir, group);
        for (i = lane8Word(dir + 52 + group * 2); i < end; ++i) {
            uint8_t *record = dir + (uint16_t)lane8Word(dir + 100 + i * 12);
            uint8_t *table = lane8Address(window, base, resLong(record + 90));
            for (j = 0; j < lane8Word(table + 4); ++j) {
                uint8_t *item = table + (uint16_t)lane8Word(table + 100 + 12 * j);
                if (lane8Word(item + 32) == id && item[29]) {
                    memcpy(out, item, 38);
                    return 1;
                }
            }
        }
    }
    return 0;
}

int16_t w2d_initResources(uint32_t base, uint32_t *directory, uint32_t *cache, int16_t *current, int16_t *variant, uint8_t *window, uint8_t *archive, uint8_t *dat, uint8_t *header, uint8_t *entry, uint32_t *frame, uint32_t headerAddress)
{
    uint8_t *dir;
    int16_t file;
    uint32_t size;
    int i;
    *current = -1;
    file = W2D_CALL(w2d_l8_archive)(archive);
    if (!file || W2D_CALL(w2d_l8_member)(dat, file) < 0) return 8;
    W2D_CALL(w2d_l8_archiveRead)(headerAddress, 12, file);
    size = resLong(header + 8);
    *directory = W2D_CALL(w2d_l8_allocate)(size);
    if (!*directory) return 10;
    dir = lane8Address(window, base, *directory);
    W2D_CALL(w2d_l8_archiveRead)(*directory, (uint16_t)size, file);
    for (i = 0; i < lane8Word(dir + 4); ++i) {
        uint8_t *record;
        int16_t type;
        memcpy(entry, dir + 96 + i * 12, 12);
        record = dir + (uint16_t)lane8Word(entry + 4);
        if (!(record[83] & 1)) continue;
        if (W2D_CALL(w2d_l8_member)(record, file) < 0) return 8;
        W2D_CALL(w2d_l8_archiveRead)(headerAddress, 12, file);
        size = resLong(header + 8);
        type = lane8Word(header);
        if ((type == 2 && *variant != 0) || (type == 24 && *variant != 1) ||
            (type == 25 && *variant != 2) || (type == 26 && *variant != 3)) continue;
        if (record[83] & 2) {
            int16_t handle = (int32_t)size < 16000 ? W2D_CALL(w2d_l8_alloc16)() : W2D_CALL(w2d_l8_alloc64)();
            resStore(record + 90, *frame);
            record[81] = 0;
            lane8Store(record + 88, handle);
            W2D_CALL(w2d_l8_lock)(handle);
        } else {
            uint32_t data = W2D_CALL(w2d_l8_allocate)(size);
            resStore(record + 90, data);
            record[81] = 1;
            if (!data) return 10;
        }
        W2D_CALL(w2d_l8_archiveRead)(resLong(record + 90), (uint16_t)size, file);
        record[80] = 1;
    }
    W2D_CALL(w2d_l8_archiveClose)(file);
    if ((int32_t)resLong(dir) > 0) {
        *cache = W2D_CALL(w2d_l8_allocate)(resLong(dir));
        if (!*cache) return 10;
    }
    return 0;
}
