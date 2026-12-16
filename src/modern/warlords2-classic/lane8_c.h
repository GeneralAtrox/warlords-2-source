#ifndef WARLORDS2_CLASSIC_LANE8_C_H
#define WARLORDS2_CLASSIC_LANE8_C_H

#include <stdint.h>

#include "block_hooks.h"

/* Lane 8 batch c: the map cursor animation driver (overlay 177b), the map selection beacons (828e:0af3-0b27)
 * and the tile copy dispatch set-up (152a:0251), WARLORD2.EXE 1.02. Block-form: each function takes the
 * original's globals as blocks with the original byte layout. */

/* The animation block at DS 0x1248 (28 bytes): the last BIOS tick (dword), the cursor animation (kind, frame
 * counter, first frame, square x, y at 0x124c-0x1254), the ambient tick counter and count (0x1256, 0x1258),
 * the phase (0x125a, 0..7) and the first frame of each kind (0x125c). */
enum {
    W2C_L8C_ANIM_LAST = 0,
    W2C_L8C_ANIM_KIND = 4,
    W2C_L8C_ANIM_COUNTER = 6,
    W2C_L8C_ANIM_FRAME = 8,
    W2C_L8C_ANIM_X = 10,
    W2C_L8C_ANIM_Y = 12,
    W2C_L8C_ANIM_PHASE = 18,
    W2C_L8C_ANIM_BASES = 20,
    W2C_L8C_ANIM_BYTES = 28
};

static inline uint16_t w2c_l8cGet16(const uint8_t *block, unsigned at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static inline void w2c_l8cPut16(uint8_t *block, unsigned at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* Original callees. */
W2C_CALLEE(void, w2c_l8cRedrawSquare, (int16_t x, int16_t y));                            /* 8611:0238 */
W2C_CALLEE(void, w2c_l8cBlitAnimFrame, (int16_t x, int16_t y, int16_t frame, int16_t a)); /* 177b:01a1 */
W2C_CALLEE(int16_t, w2c_l8cNearMidnight, (void));                                         /* 7ecb:0a7c */
W2C_CALLEE(int16_t, w2c_l8cBiosTime, (int16_t command, uint32_t *ticks));                 /* 1000:1bcf */

/* 177b:003d: the cursor animation's square redrawn when it is running, and the animation stopped. */
void w2c_stopMapCursorAnim(uint8_t *anim);
/* 177b:0161: on every fourth call number (the low two bits of the argument clear), with an animation running,
 * one frame of it drawn and the frame counter stepped (0..3). */
void w2c_stepMapCursorAnimFrame(int16_t phase, uint8_t *anim);
/* 177b:005f: four steps, 4 down to 1. */
void w2c_runMapCursorAnimCycle(uint8_t *anim);
/* 177b:011f: when it is not just before midnight and the BIOS tick count changed, the phase advances and
 * steps the animation. */
void w2c_tickMapAnimations(uint8_t *anim);
/* 828e:0af3. */
void w2c_clearMapSelectionBeacon(uint8_t *anim);
/* 828e:0afd and 828e:0b27: a beacon of kind 1 or 2 at a square, in the current side's first frame, run
 * through its cycle. */
void w2c_flashMapBeaconStyle1(int16_t x, int16_t y, uint8_t *anim, const uint8_t *side, const uint8_t *sideFrames);
void w2c_flashMapBeaconStyle2(int16_t x, int16_t y, uint8_t *anim, const uint8_t *side, const uint8_t *sideFrames);
/* 152a:0251: the tile copy dispatch words at DS 0x3f60 (2) and 0x3f62 (0x550). */
void w2c_initTileCopyDispatch(uint8_t *dispatch);

#endif
