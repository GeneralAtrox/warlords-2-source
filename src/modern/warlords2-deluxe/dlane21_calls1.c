#include "dlane21_calls.h"

static void append(uint16_t *calls, uint16_t value)
{
    if (calls[0] < 20224) {
        calls[calls[0] / 2] = value;
        calls[0] += 2;
    }
}

uint16_t w2d_l21_imageSize(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint32_t w2d_l21_ticksLong(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_refreshAnimations(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_reserveFrame(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_closeMovie(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_openMovie(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_hideMouse(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_playOnce(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_playLoop(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_releaseFrame(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_showMouse(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_animEvent(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_startDriver(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_clearComm(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_localPlayer(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_initDice(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_playerCount(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_sendPacket(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_receivePacket(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_seedDice(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_pollComm(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_available(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_readPacket(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_dispatchPacket(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint32_t w2d_l21_timeLong(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_myNumber(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_broadcastSeed(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_seedPoll(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_paletteRun(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_decodeColors(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    return calls[2 * service];
}

uint16_t w2d_l21_literal(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    return calls[2 * service];
}

uint16_t w2d_l21_fillPixels(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_fillPairs(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_putPixel(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_openFile(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_readHeader(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_seekMovie(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_closeFile(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_mapPage(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_palette256(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_delta(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_palette64(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_lineDelta(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_black(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_byteRun(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_uncompressed(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_position(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint32_t w2d_l21_frameAddressLong(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_blit(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    return calls[2 * service];
}

uint16_t w2d_l21_readFrame(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}
