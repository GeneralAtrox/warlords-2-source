#include "dlane7.h"

/* Deluxe 2.2.4 segment 1762: the peer wait (1f1b), its callers, commands 0x30 to 0x59 and two receivers. */

/* 1762:1f1b: waits for the other players. Marks this player's byte, sends 0x2f and 0x32, then polls until
 * the ready byte is set or wait * 18 ticks pass, resending 0x2f every 90 ticks (from the second time on with
 * the waiting message ds:0x959 up). On a timeout asks the question at ds:0x981 whether to keep waiting:
 * yes waits again, no calls 1eba:0465 and returns 0. Returns 1 once ready. */
uint8_t w2d_sendBarrierSync(int16_t wait, uint8_t *net)
{
    uint8_t shown = 0, again = 0;
    int16_t i;
    for (i = 0; i < 8; i++)
        net[DL7_NET_PEERS + i] = 0;
    net[DL7_NET_PEERS + W2D_CALL(w2d_l7_myNumber)()] = 1;
    net[DL7_NET_READY] = net[DL7_NET_NETWORK] == 0;
    DL7_SEND(0x2f, NULL, 0);
    DL7_SEND(0x32, NULL, 0);
    for (;;) {
        const uint32_t start = W2D_CALL(w2d_l7_ticks)();
        const int32_t deadline = (int32_t)(start + (uint32_t)(int32_t)(int16_t)(uint16_t)(wait * 0x12));
        uint32_t next = start + 0x5a;
        while (net[DL7_NET_READY] == 0 && (int32_t)W2D_CALL(w2d_l7_ticks)() <= deadline) {
            W2D_CALL(w2d_l7_poll)();
            if ((int32_t)W2D_CALL(w2d_l7_ticks)() < (int32_t)next)
                continue;
            if (again && !shown) {
                W2D_CALL(w2d_l7_showWait)(DL7_DS(0x959), 0, 0);
                shown = 1;
            }
            if (!again)
                again = 1;
            DL7_SEND(0x2f, NULL, 0);
            next += 0x5a;
        }
        if (shown)
            W2D_CALL(w2d_l7_closeWait)();
        if (net[DL7_NET_READY] != 0)
            return 1;
        if (!W2D_CALL(w2d_l7_ask)(DL7_DS(0x981), DL7_DS(0x98a), DL7_DS(0x9ba), DL7_DS(0x9bb), DL7_DS(0x9e2)))
            break;
    }
    W2D_CALL(w2d_l7_giveUp)();
    return 0;
}

/* 1762:1ee7: unless the byte at ds:0xa8 is set: 91a2:24f3(side), command 0x2e with the side, then the wait
 * (30). Returns the wait's result, or 0. */
uint8_t w2d_ccRandomProgress(int16_t side, const uint8_t *busy, uint8_t *net, uint8_t *work)
{
    if (busy[0] != 0)
        return 0;
    W2D_CALL(w2d_l7_prepareSide)(side);
    dl7_wr16(work, (uint16_t)side);
    DL7_SEND(0x2e, work, 2);
    memset(work, 0, 2);
    return w2d_sendBarrierSync(0x1e, net);
}

/* 1762:2053: command 0x48, 0x6e bytes: the text (strcpy into 100 bytes), 8 bytes of the caller's and a word. */
void w2d_sendGameAnnounce(const uint8_t *text, const uint8_t *code, int16_t value, uint8_t *work)
{
    uint16_t k = 0;
    do
        work[k] = text[k];
    while (text[k++] != 0);
    memcpy(work + 0x64, code, 8);
    dl7_wr16(work + 0x6c, (uint16_t)value);
    DL7_SEND(0x48, work, 0x6e);
    memset(work, 0, 0x6e);
}

/* 1762:209c: command 0x3f with the 12 bytes at 0x175 and an _xDice(1, 30000) roll, then the wait (30). */
uint8_t w2d_sendGameHeader12(const uint8_t *gs, uint8_t *net, uint8_t *work)
{
    memcpy(work, gs + 0x175, 0xc);
    dl7_wr16(work + 0xc, (uint16_t)W2D_CALL(w2d_l7_dice)(1, 30000, 0));
    DL7_SEND(0x3f, work, 0xe);
    memset(work, 0, 0xe);
    return w2d_sendBarrierSync(0x1e, net);
}

/* 1762:20e5: the sync tail, then command 0x30 with this player's number (taken first). */
void w2d_ccQuit(uint8_t *work)
{
    dl7_wr16(work, (uint16_t)W2D_CALL(w2d_l7_myNumber)());
    dl7_netSync();
    DL7_SEND(0x30, work, 2);
    memset(work, 0, 2);
}

/* 1762:211b, 2181, 21ad and 23f5: two or three words. */
static void send_words(int16_t cmd, int16_t a, int16_t b, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    DL7_SEND(cmd, work, 4);
}

/* 1762:211b: command 0x4b with two words. */
void w2d_ccMovePath(int16_t a, int16_t b, uint8_t *work)
{
    send_words(0x4b, a, b, work);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:2157: command 0x4d. */
void w2d_ccMove(void)
{
    DL7_SEND(0x4d, NULL, 0);
    dl7_netSync();
}

/* 1762:2181: command 0x4e with two words, then 1def:01eb alone. */
void w2d_sendSetGroupPosition(int16_t a, int16_t b, uint8_t *work)
{
    send_words(0x4e, a, b, work);
    W2D_CALL(w2d_l7_commUpdateAll)();
    memset(work, 0, 4);
}

/* 1762:21ad: command 0x4f with two words. */
void w2d_sendMoveStepResult(int16_t a, int16_t b, uint8_t *work)
{
    send_words(0x4f, a, b, work);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:23ca: command 0x54 with a word. */
void w2d_ccKillSide(int16_t a, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    DL7_SEND(0x54, work, 2);
    dl7_netSync();
    memset(work, 0, 2);
}

/* 1762:23f5: command 0x55 with three words; no sync. */
void w2d_sendCityCaptureNotice(int16_t a, int16_t b, int16_t c, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    dl7_wr16(work + 4, (uint16_t)c);
    DL7_SEND(0x55, work, 6);
    memset(work, 0, 6);
}

/* 1762:2422: command 0x56 with this player's number, only when the byte at ds:0x1e22 is set; no sync. */
void w2d_sendPlayerLeft(const uint8_t *flag, uint8_t *work)
{
    if (flag[0] == 0)
        return;
    dl7_wr16(work, (uint16_t)W2D_CALL(w2d_l7_myNumber)());
    DL7_SEND(0x56, work, 2);
    memset(work, 0, 2);
}

/* 1762:2450: command 0x57. */
void w2d_sendShowVictory(void)
{
    DL7_SEND(0x57, NULL, 0);
    dl7_netSync();
}

/* 1762:247a: command 0x58 with a word. */
void w2d_sendSideWordBroadcast(int16_t a, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    DL7_SEND(0x58, work, 2);
    dl7_netSync();
    memset(work, 0, 2);
}

/* 1762:24a5: command 0x59 with the caller's 0x32 bytes; no sync. */
void w2d_ccChat(const uint8_t *data)
{
    DL7_SEND(0x59, data, 0x32);
}

/* 1762:24bc: applies a received group (the 0x2a-byte layout command 0xb sends): the leader at index +2 and the
 * members at the long indices from +6 become far pointers (army segment) at ds:0x804c and ds:0x8028 (eight
 * slots, the rest cleared); members get bit 0 of their word +0xc set; the first army of type 0x1c is kept at
 * ds:0x8048; the count goes to ds:0x7fe8 and "more than one" to ds:0xebe; members after the first take the
 * words at +0x26 and +0x28 as their +0x12 and +0x14. Finally 91a2:33ca(x, y, 0) for the leader's square when
 * 91a2:31d4(x, y) allows it. group is ds:0x7fe8..0x804f; armies is the army segment at 0x8880. */
void w2d_msgApplyGroups(const uint8_t *info, uint8_t *armies, uint8_t *group, uint8_t *multiple)
{
    uint8_t *slots = group + 0x40, *special = group + 0x60, *current = group + 0x64;
    const uint8_t *leader;
    uint16_t at;
    int16_t i;
    dl7_wr32(special, 0);
    at = (uint16_t)(dl7_rd16(info + 2) * DL7_ARMY_SIZE + DL7_ARMY_BASE);
    dl7_wr16(current + 2, DL7_ARMY_SEG);
    dl7_wr16(current, at);
    if (armies[(uint16_t)(at - DL7_ARMY_BASE) + 4] == 0x1c)
        dl7_wr32(special, dl7_rd32(current));
    for (i = 0; i < (int16_t)dl7_rd16(info); i++) {
        at = (uint16_t)(dl7_rd16(info + 6 + 4 * i) * DL7_ARMY_SIZE + DL7_ARMY_BASE);
        dl7_wr16(slots + 4 * i + 2, DL7_ARMY_SEG);
        dl7_wr16(slots + 4 * i, at);
        armies[(uint16_t)(at - DL7_ARMY_BASE) + 0xc] |= 1;
        if (dl7_rd32(special) == 0 && armies[(uint16_t)(at - DL7_ARMY_BASE) + 4] == 0x1c)
            dl7_wr32(special, dl7_rd32(slots + 4 * i));
    }
    for (; i < 8; i++)
        dl7_wr32(slots + 4 * i, 0);
    dl7_wr16(group, dl7_rd16(info));
    multiple[0] = (int16_t)dl7_rd16(group) > 1;
    for (i = 1; i < (int16_t)dl7_rd16(group); i++) {
        uint8_t *member = armies + (uint16_t)(dl7_rd16(slots + 4 * i) - DL7_ARMY_BASE);
        dl7_wr16(member + 0x12, dl7_rd16(info + 0x26));
        dl7_wr16(member + 0x14, dl7_rd16(info + 0x28));
    }
    leader = armies + (uint16_t)(dl7_rd16(current) - DL7_ARMY_BASE);
    if (W2D_CALL(w2d_l7_canSelect)((int16_t)dl7_rd16(leader), (int16_t)dl7_rd16(leader + 2)))
        W2D_CALL(w2d_l7_selectAt)((int16_t)dl7_rd16(leader), (int16_t)dl7_rd16(leader + 2), 0);
}

/* 1762:2606: copies the 0x1d bytes after an index word into record index of 0x60b (game-state segment), then
 * calls bb3d:002d. */
void w2d_msgSetupName(const uint8_t *info, uint8_t *gs)
{
    const uint8_t *name = info + 2;
    uint8_t *record = gs + (uint16_t)(dl7_rd16(info) * 0x1d + 0x60b);
    int16_t i;
    for (i = 0; i < 0x1d; i++)
        record[i] = name[i];
    W2D_CALL(w2d_l7_afterRecord)();
}
