#include "lane8_c.h"

#include "map_anim_cursor.h"

W2C_CALLEE_HOOK(void, w2c_l8cRedrawSquare, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8cBlitAnimFrame, (int16_t x, int16_t y, int16_t frame, int16_t a))
W2C_CALLEE_HOOK(int16_t, w2c_l8cNearMidnight, (void))
W2C_CALLEE_HOOK(int16_t, w2c_l8cBiosTime, (int16_t command, uint32_t *ticks))

static int16_t word(const uint8_t *anim, unsigned at)
{
    return (int16_t)w2c_l8cGet16(anim, at);
}

void w2c_stopMapCursorAnim(uint8_t *anim)
{
    if (word(anim, W2C_L8C_ANIM_KIND) != 0)
        W2C_CALL(w2c_l8cRedrawSquare)(word(anim, W2C_L8C_ANIM_X), word(anim, W2C_L8C_ANIM_Y));
    w2c_l8cPut16(anim, W2C_L8C_ANIM_KIND, 0);
}

void w2c_stepMapCursorAnimFrame(int16_t phase, uint8_t *anim)
{
    int16_t kind = word(anim, W2C_L8C_ANIM_KIND);
    int16_t counter = word(anim, W2C_L8C_ANIM_COUNTER);

    if ((phase & 3) != 0 || kind == 0)
        return;
    W2C_CALL(w2c_l8cBlitAnimFrame)(word(anim, W2C_L8C_ANIM_X), word(anim, W2C_L8C_ANIM_Y),
                                   (int16_t)(word(anim, W2C_L8C_ANIM_BASES + 2 * (uint16_t)kind) + counter),
                                   word(anim, W2C_L8C_ANIM_FRAME));
    w2c_l8cPut16(anim, W2C_L8C_ANIM_COUNTER, (uint16_t)((counter + 1) & 3));
}

void w2c_runMapCursorAnimCycle(uint8_t *anim)
{
    for (int16_t step = 4; step > 0; --step)
        w2c_stepMapCursorAnimFrame(step, anim);
}

void w2c_tickMapAnimations(uint8_t *anim)
{
    uint32_t now = 0;
    uint16_t phase;

    if (W2C_CALL(w2c_l8cNearMidnight)() != 0)
        return;
    W2C_CALL(w2c_l8cBiosTime)(0, &now);
    if (now == (uint32_t)(w2c_l8cGet16(anim, W2C_L8C_ANIM_LAST) | w2c_l8cGet16(anim, W2C_L8C_ANIM_LAST + 2) << 16))
        return;
    w2c_l8cPut16(anim, W2C_L8C_ANIM_LAST, (uint16_t)now);
    w2c_l8cPut16(anim, W2C_L8C_ANIM_LAST + 2, (uint16_t)(now >> 16));
    phase = (uint16_t)((w2c_l8cGet16(anim, W2C_L8C_ANIM_PHASE) + 1) & 7);
    w2c_l8cPut16(anim, W2C_L8C_ANIM_PHASE, phase);
    w2c_stepMapCursorAnimFrame((int16_t)phase, anim);
}

void w2c_initTileCopyDispatch(uint8_t *dispatch)
{
    w2c_l8cPut16(dispatch, 2, 0x550);
    w2c_l8cPut16(dispatch, 0, 2);
}

void w2c_clearMapSelectionBeacon(uint8_t *anim)
{
    w2c_stopMapCursorAnim(anim);
}

static void flash(int16_t x, int16_t y, int16_t kind, uint8_t *anim, const uint8_t *side, const uint8_t *sideFrames)
{
    W2cCursorAnim cursor;

    cursor.kind = word(anim, W2C_L8C_ANIM_KIND);
    cursor.counter = word(anim, W2C_L8C_ANIM_COUNTER);
    cursor.frame = word(anim, W2C_L8C_ANIM_FRAME);
    cursor.x = word(anim, W2C_L8C_ANIM_X);
    cursor.y = word(anim, W2C_L8C_ANIM_Y);
    w2c_startMapCursorAnim(&cursor, x, y, kind, word(sideFrames, 2 * (uint16_t)word(side, 0)));
    w2c_l8cPut16(anim, W2C_L8C_ANIM_KIND, (uint16_t)cursor.kind);
    w2c_l8cPut16(anim, W2C_L8C_ANIM_COUNTER, (uint16_t)cursor.counter);
    w2c_l8cPut16(anim, W2C_L8C_ANIM_FRAME, (uint16_t)cursor.frame);
    w2c_l8cPut16(anim, W2C_L8C_ANIM_X, (uint16_t)cursor.x);
    w2c_l8cPut16(anim, W2C_L8C_ANIM_Y, (uint16_t)cursor.y);
    w2c_runMapCursorAnimCycle(anim);
}

void w2c_flashMapBeaconStyle1(int16_t x, int16_t y, uint8_t *anim, const uint8_t *side, const uint8_t *sideFrames)
{
    flash(x, y, 1, anim, side, sideFrames);
}

void w2c_flashMapBeaconStyle2(int16_t x, int16_t y, uint8_t *anim, const uint8_t *side, const uint8_t *sideFrames)
{
    flash(x, y, 2, anim, side, sideFrames);
}
