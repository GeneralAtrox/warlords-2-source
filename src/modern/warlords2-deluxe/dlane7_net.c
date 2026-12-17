#include "dlane7.h"

/* Deluxe 2.2.4 segment 1762: the network command senders. Each sends one command with _xSendData (1def:0074);
 * most follow it with the sync tail: an empty command 0x4a and 1def:01eb. A sender's payload is built where
 * the original builds it on its stack: in work, cleared again before the return. */

/* The sync tail: _xSendData(0x4a, NULL, 0) then 1def:01eb. */
void dl7_netSync(void)
{
    DL7_SEND(0x4a, NULL, 0);
    W2D_CALL(w2d_l7_commUpdateAll)();
}

/* The sync tail, only when the side to move is human and, in a network game, the session byte is set. */
void dl7_netSyncIfLocal(const uint8_t *net, const uint8_t *gs)
{
    const uint16_t human = dl7_rd16(gs + (uint16_t)(DL7_GS_HUMAN + 2 * dl7_rd16(gs + DL7_GS_SIDE)));
    if (net[DL7_NET_NETWORK] != 0 && net[DL7_NET_SESSION] != 0 && human == 1)
        dl7_netSync();
    else if (net[DL7_NET_NETWORK] == 0 && human == 1)
        dl7_netSync();
}

/* Sends a word index and the record at base + index * size of the game-state segment, then syncs. */
void dl7_sendRecord(int16_t index, const uint8_t *gs, uint16_t base, uint16_t size, int16_t cmd, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)index);
    memcpy(work + 2, gs + (uint16_t)(base + index * size), size);
    DL7_SEND(cmd, work, size + 2);
    dl7_netSync();
    memset(work, 0, (size_t)size + 2);
}

/* 1762:0ff5: passes its two words to 9789:024c and returns that routine's result. */
int16_t w2d_setStackDestinationThunk(int16_t a, int16_t b)
{
    return W2D_CALL(w2d_l7_call9789)(a, b);
}

/* 1762:1008: command 0x4c, then the sync tail. The original loads both arguments and never uses them. */
void w2d_sendEndPathPreview(int16_t a, int16_t b)
{
    (void)a;
    (void)b;
    DL7_SEND(0x4c, NULL, 0);
    dl7_netSync();
}

/* 1762:103c: command 4. */
void w2d_sendClearStackDestination(const uint8_t *net, const uint8_t *gs)
{
    DL7_SEND(4, NULL, 0);
    dl7_netSyncIfLocal(net, gs);
}

/* 1762:10af: command 5. */
void w2d_sendClearPathOverlay(const uint8_t *net, const uint8_t *gs)
{
    DL7_SEND(5, NULL, 0);
    dl7_netSyncIfLocal(net, gs);
}

/* 1762:1122: command 6. */
void w2d_ccDeselect(void)
{
    DL7_SEND(6, NULL, 0);
    dl7_netSync();
}

/* 1762:114c: command 7 with the army's index as a long. army is the offset of its far pointer. */
void w2d_ccSelectGroup(uint16_t army, uint8_t *work)
{
    dl7_wr32(work, (uint32_t)dl7_armyIndex(army));
    DL7_SEND(7, work, 4);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:11a0: command 8 with the index of the army whose far pointer is at ds:0x804c. */
void w2d_sendStackFlag40(const uint8_t *current, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)dl7_armyIndex(dl7_rd16(current)));
    DL7_SEND(8, work, 2);
    dl7_netSync();
    memset(work, 0, 2);
}

/* 1762:11f4: command 9 with the index of the army at ds:0x804c. */
void w2d_sendStackDeactivate(const uint8_t *current, const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)dl7_armyIndex(dl7_rd16(current)));
    DL7_SEND(9, work, 2);
    dl7_netSyncIfLocal(net, gs);
    memset(work, 0, 2);
}

/* 1762:1291: command 0xa with two words. */
void w2d_sendMoveStackTo(int16_t a, int16_t b, const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    DL7_SEND(0xa, work, 4);
    dl7_netSyncIfLocal(net, gs);
    memset(work, 0, 4);
}

/* 1762:1314: command 0xb, 0x2a bytes: the count, the army's index (long), one long index per army of the list
 * (far pointers into the army segment) and the army's words at +0x12 and +0x14. Slots past the count are not
 * written (the original sends its stack there). */
void w2d_ccApplyGroups(int16_t count, const uint8_t *armies, const uint8_t *army, const uint8_t *list,
                  const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    int16_t i;
    dl7_wr16(work, (uint16_t)count);
    dl7_wr32(work + 2, (uint32_t)((int32_t)(army - armies) / DL7_ARMY_SIZE));
    for (i = 0; i < count; i++)
        dl7_wr32(work + 6 + 4 * i, (uint32_t)dl7_armyIndex(dl7_rd16(list + 4 * i)));
    dl7_wr16(work + 0x26, dl7_rd16(army + 0x12));
    dl7_wr16(work + 0x28, dl7_rd16(army + 0x14));
    DL7_SEND(0xb, work, 0x2a);
    dl7_netSyncIfLocal(net, gs);
    memset(work, 0, 0x2a);
}
