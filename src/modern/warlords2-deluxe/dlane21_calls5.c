#include "dlane21_calls.h"

static void append(uint16_t *calls, uint16_t value)
{
    if (calls[0] < 20224) {
        calls[calls[0] / 2] = value;
        calls[0] += 2;
    }
}

uint16_t w2d_l21_loadBanners(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_applyFog(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_redrawMap(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_redrawStatus(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_createFolder(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_buildSavePath(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_openSave(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    --calls[2 * service];
    return calls[2 * service];
}

uint16_t w2d_l21_writeSave(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint32_t w2d_l21_lengthLong(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_saveOrders(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}
