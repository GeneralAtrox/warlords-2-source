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

/* 1c2a:070e  Stop every 54-byte animation record up to the signed count. */
void w2d_xStopAllAnim(uint8_t *count, uint8_t *records)
{
    for (int j = 0; j < S(count, 0); ++j) {
        uint8_t *r = &records[j * 54];
        r[52] = 0;
    }
}

/* 1c2a:0734  Suspend every 54-byte animation record up to the signed count. */
void w2d_xSuspendAllAnim(uint8_t *count, uint8_t *records)
{
    for (int j = 0; j < S(count, 0); ++j) {
        uint8_t *r = &records[j * 54];
        r[53] = 1;
    }
}

/* 1c2a:075a  Start every 54-byte animation record up to the signed count. */
void w2d_xStartAllAnim(uint8_t *count, uint8_t *records)
{
    for (int j = 0; j < S(count, 0); ++j) {
        uint8_t *r = &records[j * 54];
        r[52] = 1;
        r[53] = 0;
        r[3] = 0;
        W(r, 38) = 0;
        r[37] = 1;
        r[4] = 0;
    }
}

/* 1c2a:07d1  Resume every 54-byte animation record up to the signed count. */
void w2d_xResumeAllAnim(uint8_t *count, uint8_t *records)
{
    for (int j = 0; j < S(count, 0); ++j) {
        uint8_t *r = &records[j * 54];
        r[53] = 0;
    }
}

/* 1c2a:07f7  Image 8 metadata sets both extents relative to X, including the bottom edge at 0890. */
void w2d_xResetAnimBounds(uint8_t *count, uint8_t *records, uint16_t *calls)
{
    for (int i = 0; i < S(count, 0); ++i) {
        uint8_t *r = &records[i * 54];
        if (w2d_l21_imageSize(calls, 1, 8, W(r, 6))) {
            W(r, 40) = W(r, 48);
            W(r, 42) = W(r, 50);
            W(r, 44) = LO(W(r, 48) + calls[60] - 1);
            W(r, 46) = LO(W(r, 48) + calls[61] - 1);
            r[52] = 0;
            r[37] = 0;
        }
    }
}

/* 1c2a:08db  Signed tick delta outside 1..5 becomes five. Refresh once for any changed frame. */
void w2d_xAdvanceAnim(uint8_t *count, uint8_t *records, uint8_t *busy, uint32_t *last, uint16_t *calls)
{
    if (*busy || !S(count, 0))
        return;
    uint32_t now = w2d_l21_ticksLong(calls, 1);
    if (now == *last)
        return;
    uint32_t delta = now - *last;
    if (delta > 5)
        delta = 5;
    *last = now;
    int changed = 0;
    for (int i = 0; i < S(count, 0); ++i) {
        uint8_t *r = &records[54 * i];
        if (r[53] || !r[52])
            continue;
        r[4] = (uint8_t)(r[4] + delta);
        if (r[4] < r[26 + W(r, 38)])
            continue;
        W(r, 38) = LO((S(r, 38) + 1) % r[5]);
        r[4] = 0;
        r[37] = 1;
        changed = 1;
        if (r[2]) {
            if (!W(r, 38))
                ++r[3];
            if ((int8_t)r[3] >= (int8_t)r[2])
                r[52] = 0;
        }
    }
    if (changed)
        w2d_l21_refreshAnimations(calls, 2);
}

/* 1c2a:0a9f  Return minus one for both coordinates when the ID is absent. */
void w2d_xGetAnimPosition(int16_t id, int16_t *x, int16_t *y, uint8_t *count, uint8_t *records)
{
    *x = *y = -1;
    int index = w2d_xGetAnimIndex(id, count, records);
    if (index >= 0) {
        uint8_t *r = &records[index * 54];
        *x = S(r, 48);
        *y = S(r, 50);
    }
}

/* 1c2a:0aec  Set position and request redraw of the animation and screen. */
void w2d_xSetAnimPosition(int16_t id, int16_t x, int16_t y, uint8_t *count, uint8_t *records, uint8_t *refresh)
{
    int index = w2d_xGetAnimIndex(id, count, records);
    if (index >= 0) {
        uint8_t *r = &records[index * 54];
        W(r, 48) = LO(x);
        W(r, 50) = LO(y);
        r[37] = 1;
        *refresh = 1;
    }
}

/* 1c2a:0b3e  Add signed offsets and request redraw of the animation and screen. */
void w2d_xMoveAnim(int16_t id, int16_t x, int16_t y, uint8_t *count, uint8_t *records, uint8_t *refresh)
{
    int index = w2d_xGetAnimIndex(id, count, records);
    if (index >= 0) {
        uint8_t *r = &records[index * 54];
        W(r, 48) = LO(W(r, 48) + x);
        W(r, 50) = LO(W(r, 50) + y);
        r[37] = 1;
        *refresh = 1;
    }
}

/* 1c2a:0b90  Allocate 64000 bytes, select one-shot or loop playback, then restore cursor and report interruption. */
int16_t w2d_xPlayFlic(uint32_t path, int16_t x, int16_t y, int16_t flags, uint8_t *loop, uint16_t *buffer, int16_t *left, int16_t *top, uint8_t *aborted, uint16_t *calls)
{
    *loop = (uint8_t)((flags & 6) != 0);
    *buffer = w2d_l21_reserveFrame(calls, 1, 64000, 0);
    if (!*buffer) {
        w2d_l21_closeMovie(calls, 2);
        return 1;
    }
    if (w2d_l21_openMovie(calls, 3, LO(path), HI(path)))
        return 1;
    w2d_l21_hideMouse(calls, 4);
    *left = x;
    *top = y;
    if (flags & 1)
        w2d_l21_playOnce(calls, 5);
    else if (flags & 2)
        w2d_l21_playLoop(calls, 6);
    w2d_l21_closeMovie(calls, 2);
    w2d_l21_releaseFrame(calls, 7, *buffer);
    w2d_l21_showMouse(calls, 8);
    return *aborted ? -1 : 0;
}

/* 1c2a:0c5f  Store the complete far callback address at DS:348e. */
void w2d_xSetAnimCallback(uint32_t handler, uint32_t *callback)
{
    *callback = handler;
}

/* 1c2a:0c6c  Dispatch the supplied word only when DS:348e is installed. */
void w2d_xNotifyAnim(int16_t event, uint32_t *callback, uint16_t *calls)
{
    if (*callback)
        w2d_l21_animEvent(calls, 1, event);
}
