#include "dlane2.h"
#include <string.h>

static int16_t get16(const uint8_t *p)
{
    int16_t n;
    memcpy(&n, p, sizeof n);
    return n;
}

static uint32_t get32(const uint8_t *p)
{
    uint32_t n;
    memcpy(&n, p, sizeof n);
    return n;
}

static void put16(uint8_t *p, uint16_t n)
{
    memcpy(p, &n, sizeof n);
}

static void put32(uint8_t *p, uint32_t n)
{
    memcpy(p, &n, sizeof n);
}

int16_t w2d_initBmapPool(uint8_t *pool, const uint8_t *threshold)
{
    int16_t available, i;
    uint16_t h = W2D_CALL(w2d_l2_poolBlock)();
    put16(pool, h);
    if (!h)
        return 11;
    put16(pool + 12, 0xffff);
    pool[41] = 0;
    W2D_CALL(w2d_l2_available)(&available);
    if (available < get16(threshold)) {
        for (i = 0; i < 5; ++i)
            put16(pool + 2 + 2 * i, 0);
        return 0;
    }
    for (i = 0; i < 5; ++i) {
        h = W2D_CALL(w2d_l2_poolBlock)();
        put16(pool + 2 + 2 * i, h);
        if (!h)
            return 11;
    }
    return 0;
}

enum { PIC_SIZE = 38, EMS_FRAME = 0xf000 };
static uint16_t allocatePicture(int32_t bytes)
{
    if (bytes > 0xc000)
        return W2D_CALL(w2d_l2_block64)();
    if (bytes > 0x8000)
        return W2D_CALL(w2d_l2_block48)();
    if (bytes > 0x4000)
        return W2D_CALL(w2d_l2_block32)();
    return W2D_CALL(w2d_l2_block16)();
}

static int16_t preparePicture(uint8_t *pic, uint8_t *old, uint8_t *active,
                              const uint8_t *shared, int32_t bytes)
{
    int16_t reuse = get16(pic + 32);
    if (!pic[22]) {
        int16_t previous = get16(active);
        if (previous >= 0) {
            if (!W2D_CALL(w2d_l2_readPic)(2, previous, old))
                return 13;
            old[29] = 0;
            W2D_CALL(w2d_l2_writePic)(2, previous, old);
        }
        put16(pic + 30, (uint16_t)get16(shared));
        put32(pic + 34, (uint32_t)EMS_FRAME << 16);
        put16(active, (uint16_t)get16(pic));
    } else if (reuse >= (pic[28] ? 0 : 1) && W2D_CALL(w2d_l2_reuse)(reuse, old)) {
        put32(pic + 34, get32(old + 34));
        put16(pic + 30, (uint16_t)get16(old + 30));
        old[29] = 0;
        W2D_CALL(w2d_l2_writePic)(2, get16(old), old);
    } else if (pic[28]) {
        put16(pic + 30, 0);
        put32(pic + 34, W2D_CALL(w2d_l2_allocateTemp)((uint32_t)bytes));
        if (!get32(pic + 34))
            return 12;
    } else {
        put16(pic + 30, allocatePicture(bytes));
        if (!get16(pic + 30))
            return 12;
        put32(pic + 34, (uint32_t)EMS_FRAME << 16);
    }
    pic[29] = 1;
    return 0;
}

static void picturePath(uint8_t *out, const uint8_t *name, const uint8_t *pic,
                        const uint8_t *resolver, uint32_t format)
{
    if (get32(resolver) && pic[23]) {
        uint32_t root = W2D_CALL(w2d_l2_locate)((int8_t)pic[23], name);
        W2D_CALL(w2d_l2_joinPath)(out, format, root, name);
    } else
        strcpy((char *)out, (const char *)name);
}

/* Packed scratch layout retains the buffers passed to Borland fnsplit and fnmerge. */
static int16_t decode(uint8_t *frame, const uint8_t *pic, const uint8_t *resolver, const uint8_t *parts)
{
    uint8_t *dir = frame, *entry = frame + 66, *archive = frame + 146;
    uint8_t *base = frame + 226, *path = frame + 306;
    uint8_t *ext = frame + 466, *name = frame + 472, *drive = frame + 482;
    int16_t file;
    uint32_t index;

    picturePath(base, pic + 2, pic, resolver, 0x457337c3UL);
    strcpy((char *)path, (const char *)base);
    strcat((char *)path, ".PCX");
    if (W2D_CALL(w2d_l2_pathExists)(path))
        return W2D_CALL(w2d_l2_decodePCX)(path, get32(pic + 34), get16(pic + 24), get16(pic + 26));

    strcpy((char *)path, (const char *)pic + 2);
    strcat((char *)path, ".PIC");
    W2D_CALL(w2d_l2_split)(path, drive, dir, name, ext);
    W2D_CALL(w2d_l2_combine)(entry, NULL, NULL, name, ext);
    W2D_CALL(w2d_l2_combine)(base, drive, dir, parts, parts + 4);
    picturePath(archive, base, pic, resolver, 0x457337dbUL);
    file = W2D_CALL(w2d_l2_openArchive)(archive);
    if (!file)
        return 5;
    index = W2D_CALL(w2d_l2_lookupPic)(entry, file);
    put32(frame + 486, index);
    if ((int32_t)index >= 0)
        W2D_CALL(w2d_l2_decodePic)(get32(pic + 34), (int16_t)index, file);
    W2D_CALL(w2d_l2_closeArchive)(file);
    return (int32_t)index < 0 ? 5 : 0;
}

int16_t w2d_xLoadPic(int16_t id, uint8_t *current, uint8_t *active, const uint8_t *shared, const uint8_t *resolver, uint8_t *frame, const uint8_t *parts)
{
    uint8_t *pic = frame + 424, *old = frame + 386;
    int16_t error;
    int32_t bytes;
    put32(frame + 462, 0);
    if (get16(current) == id)
        memcpy(pic, current, PIC_SIZE);
    else if (!W2D_CALL(w2d_l2_readPic)(2, id, pic))
        return 13;
    if (!pic[29]) {
        bytes = get16(pic + 24) * get16(pic + 26);
        put32(frame + 462, (uint32_t)bytes);
        error = preparePicture(pic, old, active, shared, bytes);
        if (error)
            return error;
        W2D_CALL(w2d_l2_map)((uint16_t)get16(pic + 30));
        if (strcmp((const char *)pic + 2, "None") != 0) {
            error = decode(frame, pic, resolver, parts);
            if (error) {
                int16_t h = get16(pic + 30);
                if (h && h != get16(shared))
                    W2D_CALL(w2d_l2_releaseBlock)((uint16_t)h);
                else if (get32(pic + 34) && h != get16(shared))
                    W2D_CALL(w2d_l2_freeTemp)(get32(pic + 34));
                return error;
            }
        }
        W2D_CALL(w2d_l2_writePic)(2, id, pic);
    }
    W2D_CALL(w2d_l2_map)((uint16_t)get16(pic + 30));
    memcpy(current, pic, PIC_SIZE);
    return 0;
}
