#include "dlane2.h"
#include <string.h>

int16_t w2d_setViewPair(int16_t x, int16_t y, uint8_t *state)
{
    memcpy(state, &x, sizeof x);
    memcpy(state + 2, &y, sizeof y);
    return 0;
}

void w2d_setBmapThreshold(int16_t value, uint8_t *threshold)
{
    memcpy(threshold, &value, sizeof value);
}

uint16_t w2d_viewIdentifier(const uint8_t *view)
{
    uint16_t id;
    memcpy(&id, view, sizeof id);
    return id;
}

void w2d_notifyView(const uint8_t *callback)
{
    uint32_t address;
    memcpy(&address, callback, sizeof address);
    if (address)
        W2D_CALL(w2d_l2_onView)();
}

void w2d_setSystemCallback(uint32_t value, uint8_t *slot)
{
    memcpy(slot, &value, sizeof value);
}

void w2d_setSystemContext(uint32_t value, uint8_t *slot)
{
    memcpy(slot, &value, sizeof value);
}

void w2d_setInitComm(uint8_t value, uint8_t *slot)
{
    *slot = value;
}

void w2d_setInitResources(uint8_t value, uint8_t *slot)
{
    *slot = value;
}

void w2d_xSetInitSound(uint8_t enable, uint8_t *flag, uint8_t *audio)
{
    *flag = enable;
    if (!enable) {
        audio[1] = 0;
        audio[0] = 0;
    }
}
