#include "dlane7.h"

/* Deluxe 2.2.4 segment 1c2a: SAGE animations (the original's names from the Deluxe tools' symbol tables, e.g.
 * SSG.EXE 0614:003d _xMarkAllAnim). The table is in segment 4e97: count is the word at 0x10, recs the ten
 * 0x36-byte records at 0x3012, flag the refresh byte at 0x3afe. A record: */
enum {
    AN_ID = 0x00,     /* word: the animation's id */
    AN_PHASE = 0x03,  /* bytes +3 and +4: cleared on start */
    AN_TICK = 0x04,
    AN_FRAMES = 0x06, /* 15 words: image ids, 0 for none */
    AN_ALWAYS = 0x24, /* byte: restore the background even when the animation has not moved */
    AN_DIRTY = 0x25,  /* byte: to be redrawn */
    AN_FRAME = 0x26,  /* word: the current frame */
    AN_X = 0x28,      /* words: the drawn rectangle x, y, x2, y2 */
    AN_Y = 0x2a,
    AN_X2 = 0x2c,
    AN_Y2 = 0x2e,
    AN_NX = 0x30,     /* words: where to draw next */
    AN_NY = 0x32,
    AN_RUN = 0x34,    /* byte: running */
    AN_HOLD = 0x35,   /* byte: suspended */
    AN_SIZE = 0x36,
    AN_MAX = 10
};

/* The image info 2719:02b6 fills (16 bytes): +2 a word, +4 a long, +8 width, +0xa height, +0xc masked. */
enum { INFO_W = 0x08, INFO_H = 0x0a, INFO_MASKED = 0x0c, INFO_SIZE = 0x10 };

static uint8_t *record(uint8_t *recs, int16_t index)
{
    return recs + (uint16_t)(index * AN_SIZE);
}

static uint16_t current_image(const uint8_t *a)
{
    return dl7_rd16(a + (uint16_t)(AN_FRAMES + 2 * dl7_rd16(a + AN_FRAME)));
}

/* 1c2a:003d _xMarkAllAnim */
void w2d_xMarkAllAnim(const uint8_t *count, uint8_t *recs, uint8_t *flag)
{
    int16_t i;
    for (i = 0; i < (int16_t)dl7_rd16(count); i++)
        record(recs, i)[AN_DIRTY] = 1;
    flag[0] = 1;
}

/* 1c2a:006b _xMarkAreaAnim: marks every animation whose rectangle meets x1..x2, y1..y2 (signed words). */
void w2d_xMarkAreaAnim(int16_t x1, int16_t y1, int16_t x2, int16_t y2, const uint8_t *count, uint8_t *recs,
                       uint8_t *flag)
{
    int16_t i;
    for (i = 0; i < (int16_t)dl7_rd16(count); i++) {
        uint8_t *a = record(recs, i);
        const int16_t x = (int16_t)dl7_rd16(a + AN_X), y = (int16_t)dl7_rd16(a + AN_Y);
        const int16_t left = (int16_t)(x1 - (int16_t)(dl7_rd16(a + AN_X2) - x + 1));
        const int16_t top = (int16_t)(y1 - (int16_t)(dl7_rd16(a + AN_Y2) - y + 1));
        if (x >= left && y >= top && x <= x2 && y <= y2)
            a[AN_DIRTY] = 1;
    }
    flag[0] = 1;
}

/* 1c2a:0181 _xDrawAnimInd: restores the background under the old rectangle (1e2b:0271, or 2929:01bf when the
 * word at ds:0x37e2 is 0) unless the animation has an image, may skip it and has not moved; draws the image
 * at the new place (19c6:0114 masked or 19c6:0088), then moves the rectangle there. 0x17 when the image's
 * info is missing, else 0. info is the original's 16-byte local. */
int16_t w2d_xDrawAnimInd(int16_t index, uint8_t *recs, const uint8_t *mode, uint8_t *info)
{
    uint8_t *a = record(recs, index);
    const int16_t nx = (int16_t)dl7_rd16(a + AN_NX), ny = (int16_t)dl7_rd16(a + AN_NY);
    if (current_image(a) != 0 && W2D_CALL(w2d_l7_imageInfo)(8, (int16_t)current_image(a), info) == 0) {
        memset(info, 0, INFO_SIZE);
        return 0x17;
    }
    if (current_image(a) == 0 || a[AN_ALWAYS] != 0 || dl7_rd16(a + AN_X) != (uint16_t)nx ||
        dl7_rd16(a + AN_Y) != (uint16_t)ny) {
        const int16_t x = (int16_t)dl7_rd16(a + AN_X), y = (int16_t)dl7_rd16(a + AN_Y);
        const int16_t x2 = (int16_t)dl7_rd16(a + AN_X2), y2 = (int16_t)dl7_rd16(a + AN_Y2);
        if (dl7_rd16(mode) != 0)
            W2D_CALL(w2d_l7_restoreRect)(x, y, x2, y2);
        else
            W2D_CALL(w2d_l7_restoreRectScreen)(x, y, x2, y2);
    }
    if (current_image(a) != 0) {
        const int16_t word = (int16_t)dl7_rd16(info + 2);
        if (info[INFO_MASKED] != 0)
            W2D_CALL(w2d_l7_drawMasked)(word, dl7_rd32(info + 4), dl7_rd32(info + 8), nx, ny);
        else
            W2D_CALL(w2d_l7_drawImage)(word, dl7_rd32(info + 4), dl7_rd32(info + 8), nx, ny);
    }
    dl7_wr16(a + AN_X, (uint16_t)nx);
    dl7_wr16(a + AN_Y, (uint16_t)ny);
    if (current_image(a) != 0) {
        dl7_wr16(a + AN_X2, (uint16_t)(nx + dl7_rd16(info + INFO_W) - 1));
        dl7_wr16(a + AN_Y2, (uint16_t)(ny + dl7_rd16(info + INFO_H) - 1));
    } else {
        dl7_wr16(a + AN_X2, (uint16_t)nx);
        dl7_wr16(a + AN_Y2, (uint16_t)ny);
    }
    memset(info, 0, INFO_SIZE);
    return 0;
}

/* 1c2a:013e _xRefreshAnim: draws every marked animation and clears its mark; returns 0. */
int16_t w2d_xRefreshAnim(const uint8_t *count, uint8_t *recs, const uint8_t *mode, uint8_t *info)
{
    int16_t i;
    for (i = 0; i < (int16_t)dl7_rd16(count); i++) {
        uint8_t *a = record(recs, i);
        if (a[AN_DIRTY] == 0)
            continue;
        w2d_xDrawAnimInd(i, recs, mode, info);
        a[AN_DIRTY] = 0;
    }
    return 0;
}

/* 1c2a:0458 _xGetAnimIndex: the index of the animation with this id, or -1. */
int16_t w2d_xGetAnimIndex(int16_t id, const uint8_t *count, uint8_t *recs)
{
    int16_t i;
    for (i = 0; i < (int16_t)dl7_rd16(count); i++)
        if (dl7_rd16(record(recs, i)) == (uint16_t)id)
            return i;
    return -1;
}

/* 1c2a:048b _xAddAnim: stores the record (passed by value; mark, running and suspended cleared) over the
 * animation with its id or as a new one (none when ten are in use), then places its rectangle at the new
 * position with the size of its first frame (not the current one). Nothing more when 2719:02b6 has no info for the image. */
void w2d_xAddAnim(const uint8_t *anim, uint8_t *count, uint8_t *recs, uint8_t *info)
{
    int16_t i = w2d_xGetAnimIndex((int16_t)dl7_rd16(anim), count, recs);
    uint8_t *a;
    if (i < 0 && (int16_t)dl7_rd16(count) >= AN_MAX)
        return;
    if (i < 0) {
        i = (int16_t)dl7_rd16(count);
        dl7_wr16(count, (uint16_t)(i + 1));
    }
    a = record(recs, i);
    memcpy(a, anim, AN_SIZE);
    a[AN_DIRTY] = 0;
    a[AN_RUN] = 0;
    a[AN_HOLD] = 0;
    if (W2D_CALL(w2d_l7_imageInfo)(8, (int16_t)dl7_rd16(a + AN_FRAMES), info) != 0) {
        dl7_wr16(a + AN_X, dl7_rd16(a + AN_NX));
        dl7_wr16(a + AN_Y, dl7_rd16(a + AN_NY));
        dl7_wr16(a + AN_X2, (uint16_t)(dl7_rd16(a + AN_NX) + dl7_rd16(info + INFO_W) - 1));
        dl7_wr16(a + AN_Y2, (uint16_t)(dl7_rd16(a + AN_NY) + dl7_rd16(info + INFO_H) - 1));
    }
    memset(info, 0, INFO_SIZE);
}

/* 1c2a:0592 _xDelAnim: clears the current image, redraws (restoring the background), then closes the gap. */
void w2d_xDelAnim(int16_t id, uint8_t *count, uint8_t *recs, const uint8_t *mode, uint8_t *info)
{
    const int16_t i = w2d_xGetAnimIndex(id, count, recs);
    uint8_t *a;
    int16_t k;
    if (i < 0)
        return;
    a = record(recs, i);
    dl7_wr16(a + (uint16_t)(AN_FRAMES + 2 * dl7_rd16(a + AN_FRAME)), 0);
    a[AN_DIRTY] = 1;
    w2d_xDrawAnimInd(i, recs, mode, info);
    a[AN_DIRTY] = 0;
    for (k = i; k < (int16_t)(dl7_rd16(count) - 1); k++)
        memcpy(record(recs, k), record(recs, (int16_t)(k + 1)), AN_SIZE);
    dl7_wr16(count, (uint16_t)(dl7_rd16(count) - 1));
}

/* 1c2a:0631 _xStartAnim: running from frame 0, marked, not suspended. */
void w2d_xStartAnim(int16_t id, const uint8_t *count, uint8_t *recs)
{
    const int16_t i = w2d_xGetAnimIndex(id, count, recs);
    uint8_t *a;
    if (i < 0)
        return;
    a = record(recs, i);
    a[AN_RUN] = 1;
    a[AN_PHASE] = 0;
    dl7_wr16(a + AN_FRAME, 0);
    a[AN_DIRTY] = 1;
    a[AN_TICK] = 0;
    a[AN_HOLD] = 0;
}

/* 1c2a:06a5 _xStopAnim */
void w2d_xStopAnim(int16_t id, const uint8_t *count, uint8_t *recs)
{
    const int16_t i = w2d_xGetAnimIndex(id, count, recs);
    if (i >= 0)
        record(recs, i)[AN_RUN] = 0;
}

/* 1c2a:06c8 _xSuspendAnim */
void w2d_xSuspendAnim(int16_t id, const uint8_t *count, uint8_t *recs)
{
    const int16_t i = w2d_xGetAnimIndex(id, count, recs);
    if (i >= 0)
        record(recs, i)[AN_HOLD] = 1;
}

/* 1c2a:06eb _xResumeAnim */
void w2d_xResumeAnim(int16_t id, const uint8_t *count, uint8_t *recs)
{
    const int16_t i = w2d_xGetAnimIndex(id, count, recs);
    if (i >= 0)
        record(recs, i)[AN_HOLD] = 0;
}
