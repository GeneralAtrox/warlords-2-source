#include "dlane2.h"
#include <string.h>

static int16_t startVideo(uint8_t *old)
{
    int16_t mode = W2D_CALL(w2d_l2_mode)();
    memcpy(old, &mode, sizeof mode);
    W2D_CALL(w2d_l2_trapDisk)();
    W2D_CALL(w2d_l2_trapBreak)();
    W2D_CALL(w2d_l2_trapError)();
    if (!W2D_CALL(w2d_l2_video)())
        return 1;
    if (!W2D_CALL(w2d_l2_ems)())
        return 2;
    if (!W2D_CALL(w2d_l2_checkMode)(25))
        return 3;
    W2D_CALL(w2d_l2_setMode)(25);
    return 0;
}

static int16_t startMouse(const uint8_t *range, uint32_t format)
{
    const uint32_t mouseDat = 0x457333d0UL;
    int16_t x, y;
    if (W2D_CALL(w2d_l2_startMouse)() < 0)
        return 4;
    memcpy(&x, range, 2);
    memcpy(&y, range + 2, 2);
    W2D_CALL(w2d_l2_mouseRange)(x, y);
    W2D_CALL(w2d_l2_mouseEnable)(1);
    if (W2D_CALL(w2d_l2_exists)(mouseDat)) {
        uint32_t line = W2D_CALL(w2d_l2_readText)(mouseDat, 0);
        if (W2D_CALL(w2d_l2_scan)(line, format, &x, &y) == 2)
            W2D_CALL(w2d_l2_mouseScale)(x, y);
    }
    W2D_CALL(w2d_l2_timer)();
    W2D_CALL(w2d_l2_videoReady)();
    return 0;
}

int16_t w2d_initSage(uint8_t *old, uint8_t *state, const uint8_t *range)
{
    int16_t error = startVideo(old);
    if (!error)
        error = startMouse(range, 0x4573340dUL);
    if (!error)
        error = W2D_CALL(w2d_l2_graphics)();
    if (!error && state[3])
        error = W2D_CALL(w2d_l2_resources)();
    if (!error)
        error = W2D_CALL(w2d_l2_bmaps)();
    if (!error && state[1] && !(uint8_t)W2D_CALL(w2d_l2_sound)())
        return 24;
    if (!error && state[2])
        error = W2D_CALL(w2d_l2_comm)();
    if (error)
        return error;
    W2D_CALL(w2d_l2_seed)();
    state[0] = (uint8_t)W2D_CALL(w2d_l2_resident)();
    state[14] = 1;
    W2D_CALL(w2d_l2_fonts)();
    return 0;
}

int16_t w2d_initGraphics(uint8_t *old, uint8_t *state, const uint8_t *range)
{
    int16_t error = startVideo(old);
    if (!error)
        error = W2D_CALL(w2d_l2_graphics)();
    if (!error)
        error = startMouse(range, 0x45733413UL);
    if (!error)
        error = W2D_CALL(w2d_l2_bmaps)();
    if (!error)
        state[14] = 1;
    return error;
}

int16_t w2d_closeSage(const uint8_t *old, uint8_t *state)
{
    uint32_t file;
    int16_t mode;
    W2D_CALL(w2d_l2_releaseKeys)();
    W2D_CALL(w2d_l2_releaseFiles)();
    if (state[2])
        W2D_CALL(w2d_l2_releaseComm)();
    if (state[1])
        W2D_CALL(w2d_l2_releaseSound)();
    if (state[3])
        W2D_CALL(w2d_l2_releaseRes)();
    W2D_CALL(w2d_l2_releaseGfx)();
    W2D_CALL(w2d_l2_releaseEms)();
    W2D_CALL(w2d_l2_releaseMouse)();
    memcpy(&mode, old, sizeof mode);
    W2D_CALL(w2d_l2_setMode)(mode);
    W2D_CALL(w2d_l2_resetVideo)();
    W2D_CALL(w2d_l2_resetDisk)();
    W2D_CALL(w2d_l2_resetBreak)();
    W2D_CALL(w2d_l2_resetError)();
    state[14] = 0;
    for (file = W2D_CALL(w2d_l2_firstFile)(0x45733419UL); file; file = W2D_CALL(w2d_l2_nextFile)())
        W2D_CALL(w2d_l2_deleteFile)(file);
    return 0;
}
