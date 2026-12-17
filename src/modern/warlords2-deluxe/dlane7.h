#ifndef WARLORDS2_DELUXE_DLANE7_H
#define WARLORDS2_DELUXE_DLANE7_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "dlane7_calls.h"

/* Deluxe 2.2.4 Lane 7, W2.EXE: SAGE zip archive routines (1f05), network command packets (1762) and SAGE
 * animations (1c2a). Every routine takes the original's memory as blocks with the original byte layout. */

/* The far value of a DGROUP address (DS = 4573h at run time), for text passed on to an original routine. */
#define DL7_DS(off) (((uint32_t)0x4573u << 16) | (uint16_t)(off))

/* ds:0x783f, two bytes: [0] = the session byte at ds:0x783f, [1] = the network-game byte at ds:0x7840. The
 * wait routine's block runs on to ds:0x784c: [5] = the peers-ready byte ds:0x7844, [6..13] = one byte per peer. */
enum { DL7_NET_SESSION = 0, DL7_NET_NETWORK = 1, DL7_NET_READY = 5, DL7_NET_PEERS = 6 };

/* Game-state segment 4ba8 (3ba8h at run time), from offset 0. */
enum {
    DL7_GS_HUMAN = 0xd0,  /* word per side: 1 for a human player */
    DL7_GS_SIDE = 0x110,  /* word: the side to move */
    DL7_GS_CITY = 0x157d, /* city records, 0x41 bytes each */
    DL7_CITY_SIZE = 0x41
};

/* Army records: segment 3dc1 (2dc1h at run time) from offset 0x8880, 0x16 bytes each. */
enum { DL7_ARMY_BASE = 0x8880, DL7_ARMY_SEG = 0x2dc1, DL7_ARMY_SIZE = 0x16 };

static inline uint16_t dl7_rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static inline void dl7_wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static inline uint32_t dl7_rd32(const uint8_t *p)
{
    return dl7_rd16(p) | (uint32_t)dl7_rd16(p + 2) << 16;
}

static inline void dl7_wr32(uint8_t *p, uint32_t v)
{
    dl7_wr16(p, (uint16_t)v);
    dl7_wr16(p + 2, (uint16_t)(v >> 16));
}

/* The index of the army record at this offset of its segment: (offset - 0x8880) / 0x16, a signed long. */
static inline int32_t dl7_armyIndex(uint16_t army)
{
    return ((int32_t)army - DL7_ARMY_BASE) / DL7_ARMY_SIZE;
}

/* _xSendData(command, data, size) and the sync tails that follow most commands (dlane7_net.c). */
#define DL7_SEND(cmd, data, size) W2D_CALL(w2d_l7_sendData)((int16_t)(cmd), (data), (uint16_t)(size))
void dl7_netSync(void);
void dl7_netSyncIfLocal(const uint8_t *net, const uint8_t *gs);
void dl7_sendRecord(int16_t index, const uint8_t *gs, uint16_t base, uint16_t size, int16_t cmd, uint8_t *work);

#include "dlane7_api.h"

#endif
