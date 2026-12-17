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

/* 1def:0006  Require callback and driver, then remember local number and initialize dice. */
int16_t w2d_xOpenComm(uint32_t *handler, uint8_t *net, uint16_t *calls)
{
    if (!*handler)
        return 28;
    if (!w2d_l21_startDriver(calls, 1))
        return 29;
    w2d_l21_clearComm(calls, 2);
    net[2] = 1;
    W(net, 0) = w2d_l21_localPlayer(calls, 3);
    w2d_l21_initDice(calls, 4);
    return 0;
}

/* 1def:003f  Clear the comm active byte. */
void w2d_xCloseComm(uint8_t *active)
{
    *active = 0;
}

/* 1def:0049  _xCommPlayerNumber in linked-donor-symbols.tsv. One offline, query the driver online. See Sage4.1/sage3.cpp:296. */
int16_t w2d_xCommPlayerNumber(uint8_t *active, uint16_t *calls)
{
    return *active ? (int16_t)w2d_l21_playerCount(calls, 1) : 1;
}

/* 1def:0060  _xCommMyNumber in linked-donor-symbols.tsv. Return zero offline and the cached player number online. See Sage4.1/sage3.cpp:301. */
int16_t w2d_xCommMyNumber(uint8_t *net)
{
    return net[2] ? S(net, 0) : 0;
}

/* 1def:0074  _xSendData in linked-donor-symbols.tsv. Sage4.1/sage3.cpp:306 message, data, size. DOS adds a six-byte header and wraps above 20000. */
void w2d_xSendData(uint8_t message, uint8_t *data, uint16_t length, uint8_t *net, uint16_t *calls)
{
    if (!net[2])
        return;
    uint8_t packet[308];
    memcpy(&packet[6], data, length);
    packet[0] = (uint8_t)(length + 6);
    packet[1] = net[0];
    W(packet, 2) = message;
    ++W(net, 5);
    if (S(net, 5) > 20000)
        W(net, 5) = 0;
    W(packet, 4) = W(net, 5);
    w2d_l21_sendPacket(calls, 1, packet[0]);
    for (int j = 0; j < packet[0]; ++j)
        ((uint8_t *)calls)[calls[0]++] = packet[j];
}

/* 1def:00fb  _xGetData in linked-donor-symbols.tsv. Consume message zero as a dice seed and return other packet lengths unchanged. */
int16_t w2d_xGetData(uint8_t *packet, uint8_t *net, uint16_t *calls)
{
    if (!net[2])
        return 0;
    int16_t size = (int16_t)w2d_l21_receivePacket(calls, 1);
    if (size && !W(packet, 2)) {
        w2d_l21_seedDice(calls, 2, W(packet, 6), W(packet, 8));
        return 0;
    }
    return size;
}

/* 1def:0157  Sage4.1/sage3.cpp:311. Poll once. Own sender advances acknowledgment, command zero seeds dice. */
void w2d_xCommUpdate(uint8_t *net, uint8_t *busy, uint16_t *calls)
{
    if (!net[2] || *busy)
        return;
    w2d_l21_pollComm(calls, 1);
    if (w2d_l21_available(calls, 2) && w2d_l21_readPacket(calls, 3)) {
        uint8_t *packet = (uint8_t *)&calls[60];
        if (packet[1] == W(net, 0))
            W(net, 3) = W(packet, 4);
        if (!W(packet, 2))
            w2d_l21_seedDice(calls, 4, W(packet, 6), W(packet, 8));
        else
            w2d_l21_dispatchPacket(calls, 5);
     
    }
}

/* 1def:01eb  Sage4.1/sage3.cpp:316. Wait for local acknowledgment in the signed 19000-count window. */
void w2d_xCommUpdateAll(uint8_t *net, uint8_t *busy, uint16_t *calls)
{
    if (!net[2] || *busy)
        return;
    int16_t sent = S(net, 5);
    for (;;) {
        w2d_l21_pollComm(calls, 1);
        if (w2d_l21_available(calls, 2) && w2d_l21_readPacket(calls, 3)) {
            uint8_t *packet = (uint8_t *)&calls[60];
            if (packet[1] == W(net, 0))
                W(net, 3) = W(packet, 4);
            if (!W(packet, 2))
                w2d_l21_seedDice(calls, 4, W(packet, 6), 0xfcbE);
            else
                w2d_l21_dispatchPacket(calls, 5);
        }
        if (S(net, 3) >= sent && (int16_t)(S(net, 3) - sent) < 19000)
            break;
    }
}

/* 1def:036d  _xCommSeedDice in linked-donor-symbols.tsv. Mark seed ready and store all 32 bits of the synchronized state. */
void w2d_xCommSeedDice(uint32_t seed, uint8_t *net)
{
    net[7] = 1;
    D(net, 8) = seed;
}

/* 1def:037f  _xCommInitDice in linked-donor-symbols.tsv. Host broadcasts the clock as command zero. Pump until seed arrives. */
void w2d_xCommInitDice(uint8_t *net, uint16_t *calls)
{
    uint32_t seed = w2d_l21_timeLong(calls, 1, 0, 0);
    if (!w2d_l21_myNumber(calls, 2))
        w2d_l21_broadcastSeed(calls, 3, 0, LO(seed), HI(seed), 4);
    while (!net[7]) {
        w2d_l21_seedPoll(calls, 4);
        net[7] = 1;
    }
}
