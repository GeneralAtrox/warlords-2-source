#include "dlane8_ui.h"

void w2d_xInitTimer(int16_t *scale, uint32_t *last)
{
    *scale = (int16_t)((int32_t)W2D_CALL(w2d_l8_measure)() * 18 / 100);
    *last = W2D_CALL(w2d_l8_clock)();
}

void w2d_xWait100(int16_t duration, int16_t *scale)
{
    W2D_CALL(w2d_l8_delay)((int16_t)(duration * *scale));
}

int16_t w2d_timerScale(int16_t *scale)
{
    return *scale;
}

void w2d_xWait(int16_t ticks)
{
    W2D_CALL(w2d_l8_future)(ticks);
    W2D_CALL(w2d_l8_wait)();
}

uint8_t w2d_xWaitOrEvent(int16_t ticks)
{
    uint32_t start = W2D_CALL(w2d_l8_clock)();
    int16_t active = W2D_CALL(w2d_l8_enabled)();
    uint8_t event = 0;
    if (active) W2D_CALL(w2d_l8_off)();
    for (;;) {
        uint32_t now = W2D_CALL(w2d_l8_clock)();
        if (W2D_CALL(w2d_l8_pending)()) {
            event = 1;
            break;
        }
        if ((int32_t)(start + (uint32_t)(int32_t)ticks) < (int32_t)now ||
            (int32_t)(start - now) > 0) break;
        W2D_CALL(w2d_l8_poll)();
    }
    if (active) W2D_CALL(w2d_l8_on)();
    return event;
}

void w2d_xSetFutureWait(int16_t ticks, uint32_t *start, uint32_t *end)
{
    *start = W2D_CALL(w2d_l8_ticks)();
    *end = *start + (uint32_t)(int32_t)ticks;
}

void w2d_xFutureWait(uint32_t *start, uint32_t *end)
{
    for (;;) {
        uint32_t now = W2D_CALL(w2d_l8_ticks)();
        W2D_CALL(w2d_l8_music)();
        W2D_CALL(w2d_l8_cycle)();
        if (!*end || (int32_t)*end <= (int32_t)now || (int32_t)(now - *start) < 0) break;
    }
    *end = 0;
}

void w2d_xTimerOn(int8_t *enabled, uint32_t *last)
{
    *enabled = 1;
    *last = W2D_CALL(w2d_l8_clock)();
}

void w2d_timerOff(int8_t *enabled)
{
    *enabled = 0;
}

int16_t w2d_xTimer(int8_t *enabled)
{
    return *enabled;
}

uint32_t w2d_timerTicks(void)
{
    return W2D_CALL(w2d_l8_clock)();
}

void w2d_setTimerInterval(int16_t interval, int16_t *period)
{
    *period = interval;
}

void w2d_postTimerEvent(uint8_t *enabled, int16_t *interval, uint32_t *last, int16_t *mouse, uint8_t *keys, int16_t *event)
{
    uint32_t now;
    int32_t elapsed;
    if (!*enabled) return;
    now = W2D_CALL(w2d_l8_clock)();
    elapsed = (int32_t)(now - *last);
    if (elapsed > *interval || elapsed < 0) {
        event[0] = 6;
        memset(event + 1, 0, 8);
        memcpy(event + 5, &now, 4);
        event[7] = mouse[0];
        event[8] = mouse[1];
        event[9] = lane8Modifiers(*keys);
        W2D_CALL(w2d_l8_post)(event);
        *last = now;
    }
}
