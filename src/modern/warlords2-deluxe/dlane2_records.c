#include "dlane2.h"
#include <string.h>

enum { PICTURE_BYTES = 38 };

static int16_t readWord(const uint8_t *p)
{
    int16_t value;
    memcpy(&value, p, sizeof value);
    return value;
}

static uint32_t addressOfPixels(const uint8_t *pic)
{
    uint32_t address;
    memcpy(&address, pic + 34, sizeof address);
    return address;
}

/* tmp is the 38-byte automatic record in the DOS caller's stack frame. */
int16_t w2d_xUnloadPic(int16_t id, uint8_t *pic, uint8_t *tmp)
{
    if (readWord(pic) == id)
        memcpy(tmp, pic, PICTURE_BYTES);
    else if (!W2D_CALL(w2d_l2_readPic)(2, id, tmp))
        return 13;
    if (tmp[29] && tmp[22]) {
        if (tmp[28])
            W2D_CALL(w2d_l2_freeTemp)(addressOfPixels(tmp));
        else
            W2D_CALL(w2d_l2_releaseBlock)((uint16_t)readWord(tmp + 30));
        memset(pic, 0xff, 2);
        tmp[29] = 0;
        W2D_CALL(w2d_l2_writePic)(2, id, tmp);
    }
    return 0;
}

uint16_t w2d_releaseSharedBmap(uint8_t *id, uint8_t *pic, const uint8_t *shared)
{
    int16_t previous = readWord(id);
    if (previous >= 0 && W2D_CALL(w2d_l2_readPic)(2, previous, pic)) {
        pic[29] = 0;
        W2D_CALL(w2d_l2_writePic)(2, previous, pic);
    }
    memset(id, 0xff, 2);
    return (uint16_t)readWord(shared);
}

void w2d_xSetBmapName(int16_t id, const uint8_t *name, uint8_t *tmp)
{
    W2D_CALL(w2d_l2_unload)(id);
    if (W2D_CALL(w2d_l2_readPic)(2, id, tmp)) {
        strcpy((char *)tmp + 2, (const char *)name);
        W2D_CALL(w2d_l2_writePic)(2, id, tmp);
    }
}

uint32_t w2d_bmapPixels(int16_t id, uint8_t *tmp)
{
    if (!W2D_CALL(w2d_l2_readPic)(2, id, tmp) || !tmp[29])
        return 0;
    return addressOfPixels(tmp);
}
