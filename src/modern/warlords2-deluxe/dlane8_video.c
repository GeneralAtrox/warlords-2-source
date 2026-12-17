#include "dlane8_ui.h"

uint8_t w2d_initVesa(uint8_t *ready, uint8_t *force, int16_t *version)
{
    if (!*ready) {
        *version = W2D_CALL(w2d_l8_probeVesa)(*force != 0);
        if (*version) *ready = 1;
    }
    return *ready;
}

int16_t w2d_vesaVersion(uint8_t *ready, uint8_t *force, int16_t *version)
{
    if (!*ready) w2d_initVesa(ready, force, version);
    return *version;
}

int16_t w2d_vesaInformation(uint8_t *ready, uint8_t *force, int16_t *version, int16_t *result)
{
    if (!*ready) w2d_initVesa(ready, force, version);
    /* On probe failure DOS returns the untouched stack word. */
    if (*ready) *result = W2D_CALL(w2d_l8_vesaInfo)();
    return *result;
}

int16_t w2d_videoSpeed(int16_t *speed)
{
    return *speed;
}

void w2d_measureVideoSpeed(int16_t *speed)
{
    int32_t start, now, batches = 0;
    int i;
    W2D_CALL(w2d_l8_color)(0);
    W2D_CALL(w2d_l8_pause)(1);
    start = (int32_t)W2D_CALL(w2d_l8_ticks)();
    now = start;
    while ((int32_t)((uint32_t)start + 9u) > now && now >= start) {
        for (i = 0; i < 8; ++i) {
            W2D_CALL(w2d_l8_pixel)(0, 0);
            W2D_CALL(w2d_l8_pixel)(400, 400);
        }
        now = (int32_t)W2D_CALL(w2d_l8_ticks)();
        ++batches;
    }
    *speed = (int16_t)(batches * 32 / 100);
}
