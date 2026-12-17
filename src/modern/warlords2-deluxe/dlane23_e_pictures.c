#include "dlane23_e.h"

/* The picture cache and the picture-to-picture copies of Deluxe 2.2.4 segment 9bca. */

enum { FIRST_PICTURE = 4, PICTURE_END = 0xcf, PICTURE_TYPE = 2, LOADED = 0x1d };
enum { MODE_PICTURES = 5, MODE0_FIRST = 4, MODE1_FIRST = 0x0e };

/* 2.2.4 9bca:0000: unloads every loaded picture from 4 up to 206 (its resource record, read into the frame
   bp-0x26, has byte 29 set), forgets the selected picture (ds:0xb8b2) and preloads the five pictures of the
   screen mode (ds:0xb5): 4..8 in mode 0, 14..18 in mode 1, none in any other mode. */
void w2d_reloadBasePictures(const int16_t *mode, int16_t *current, uint8_t *frame)
{
    int16_t id, first;

    for (id = FIRST_PICTURE; id < PICTURE_END; ++id) {
        W2D_CALL(w2d_l23_e_findPicture)(PICTURE_TYPE, id, frame);
        if (frame[LOADED] != 0)
            W2D_CALL(w2d_l23_e_unloadPic)(id);
    }
    *current = -1;
    switch (*mode) {
    case 0:
        first = MODE0_FIRST;
        break;
    case 1:
        first = MODE1_FIRST;
        break;
    default:
        return;
    }
    for (id = first; id < first + MODE_PICTURES; ++id)
        W2D_CALL(w2d_l23_e_loadPic)(id);
}

/* The frame of 9bca:09a5 and 9bca:0a38 (bp-0x54..bp-1): the target's 38-byte header, the source's, then the two
   pixel addresses. A header keeps the pitch at +0x18 and the memory handle at +0x1e. */
enum { TARGET_INFO = 0x00, SOURCE_INFO = 0x26, TARGET_BITS = 0x4c, SOURCE_BITS = 0x50 };
enum { PITCH = 0x18, HANDLE = 0x1e };

/* 2.2.4 9bca:09a5: copies a rectangle from one picture to another with _fg_blitmm. Unlike xBlit (19c6:0195) it
   loads neither picture and needs no temporary buffer: both are mapped together. Always returns 0. */
int16_t w2d_copyPictureRect(int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dst, int16_t dx,
                            int16_t dy, uint8_t *frame)
{
    uint8_t *source = frame + SOURCE_INFO, *target = frame + TARGET_INFO;
    uint32_t from, to;

    W2D_CALL(w2d_l23_e_bmapInfo)(src, source);
    W2D_CALL(w2d_l23_e_bmapInfo)(dst, target);
    W2D_CALL(w2d_l23_e_lockPair)(l23e_rd16(source, HANDLE), l23e_rd16(target, HANDLE));
    from = W2D_CALL(w2d_l23_e_sourceBits)(l23e_rd16(source, HANDLE));
    l23e_wr32(frame, SOURCE_BITS, from);
    to = W2D_CALL(w2d_l23_e_targetBits)(l23e_rd16(target, HANDLE));
    l23e_wr32(frame, TARGET_BITS, to);
    W2D_CALL(w2d_l23_e_blitMM)(from, sx, sy, w, h, to, dx, dy, l23e_rd16(source, PITCH), l23e_rd16(target, PITCH),
                               (int16_t)(l23e_rd16(source, PITCH) - w), (int16_t)(l23e_rd16(target, PITCH) - w));
    return 0;
}

/* 2.2.4 9bca:0a38: the same with _fg_transmm, so colour 0 of the source is left out. */
int16_t w2d_transPictureRect(int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dst, int16_t dx,
                             int16_t dy, uint8_t *frame)
{
    uint8_t *source = frame + SOURCE_INFO, *target = frame + TARGET_INFO;
    uint32_t from, to;

    W2D_CALL(w2d_l23_e_bmapInfo)(src, source);
    W2D_CALL(w2d_l23_e_bmapInfo)(dst, target);
    W2D_CALL(w2d_l23_e_lockPair)(l23e_rd16(source, HANDLE), l23e_rd16(target, HANDLE));
    from = W2D_CALL(w2d_l23_e_sourceBits)(l23e_rd16(source, HANDLE));
    l23e_wr32(frame, SOURCE_BITS, from);
    to = W2D_CALL(w2d_l23_e_targetBits)(l23e_rd16(target, HANDLE));
    l23e_wr32(frame, TARGET_BITS, to);
    W2D_CALL(w2d_l23_e_transMM)(from, sx, sy, w, h, to, dx, dy, l23e_rd16(source, PITCH), l23e_rd16(target, PITCH),
                                (int16_t)(l23e_rd16(source, PITCH) - w), (int16_t)(l23e_rd16(target, PITCH) - w));
    return 0;
}
