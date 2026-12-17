#include "dlane7.h"

/* Deluxe 2.2.4 segment 1762, command senders 0xc to 0x1c (see dlane7_net.c). */

/* 1762:1412: command 0xc with the caller's 0x68 bytes. */
void w2d_sendKeyedTextRecord(const uint8_t *data)
{
    DL7_SEND(0xc, data, 0x68);
    dl7_netSync();
}

/* 1762:143e: command 0xd with three words. */
void w2d_ccDiplomacyStanding(int16_t a, int16_t b, int16_t c, const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    dl7_wr16(work + 4, (uint16_t)c);
    DL7_SEND(0xd, work, 6);
    dl7_netSyncIfLocal(net, gs);
    memset(work, 0, 6);
}

/* 1762:14c7: command 0xe with a word and 0x1d bytes of the caller's. */
void w2d_ccSetupName(int16_t a, const uint8_t *data, const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    memcpy(work + 2, data, 0x1d);
    DL7_SEND(0xe, work, 0x1f);
    dl7_netSyncIfLocal(net, gs);
    memset(work, 0, 0x1f);
}

/* 1762:155b and 15fe: the army's index (long) and a word. */
static void send_army_word(int16_t cmd, uint16_t army, int16_t value, const uint8_t *net, const uint8_t *gs,
                           uint8_t *work)
{
    dl7_wr32(work, (uint32_t)dl7_armyIndex(army));
    dl7_wr16(work + 4, (uint16_t)value);
    DL7_SEND(cmd, work, 6);
    dl7_netSyncIfLocal(net, gs);
    memset(work, 0, 6);
}

/* 1762:155b: command 0xf. */
void w2d_sendSideTargetStatusA(uint16_t army, int16_t value, const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    send_army_word(0xf, army, value, net, gs, work);
}

/* 1762:15fe: command 0x10. */
void w2d_sendSideTargetStatusB(uint16_t army, int16_t value, const uint8_t *net, const uint8_t *gs, uint8_t *work)
{
    send_army_word(0x10, army, value, net, gs, work);
}

/* 1762:16a1: command 0x11, a word then the caller's 0x16-byte record. */
void w2d_sendAddArmyRecord(const uint8_t *record, int16_t value, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)value);
    memcpy(work + 2, record, 0x16);
    DL7_SEND(0x11, work, 0x18);
    dl7_netSync();
    memset(work, 0, 0x18);
}

/* 1762:16e8: command 0x12 with the army's index. */
void w2d_ccDeleteArmy(uint16_t army, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)dl7_armyIndex(army));
    DL7_SEND(0x12, work, 2);
    dl7_netSync();
    memset(work, 0, 2);
}

/* 1762:173b: command 0x13 with the army's index and its record; nothing for NULL or a record whose byte 5 is
 * 0xff. armies is the army segment at offset 0x8880. */
void w2d_ccUpdateArmy(const uint8_t *armies, const uint8_t *army, uint8_t *work)
{
    if (army == NULL || army[5] == 0xff)
        return;
    dl7_wr16(work, (uint16_t)((int32_t)(army - armies) / DL7_ARMY_SIZE));
    memcpy(work + 2, army, DL7_ARMY_SIZE);
    DL7_SEND(0x13, work, 0x18);
    dl7_netSync();
    memset(work, 0, 0x18);
}

/* 1762:17b4: command 0x33 with the side to move; no sync. */
void w2d_sendTurnStartSide(const uint8_t *gs, uint8_t *work)
{
    dl7_wr16(work, dl7_rd16(gs + DL7_GS_SIDE));
    DL7_SEND(0x33, work, 2);
    memset(work, 0, 2);
}

/* 1762:17d9: command 0x14 with a city's index and its 0x41-byte record. */
void w2d_ccUpdateCity(int16_t city, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(city, gs, DL7_GS_CITY, DL7_CITY_SIZE, 0x14, work);
}

/* 1762:1828: command 0x15 with an index and the 0xc-byte record at 0x1103. */
void w2d_ccSetQuest(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(index, gs, 0x1103, 0xc, 0x15, work);
}

/* 1762:1877: command 0x16 with an index and the 0x1d-byte record at 0xce9. */
void w2d_sendSideTargetRecord(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(index, gs, 0xce9, 0x1d, 0x16, work);
}

/* 1762:18c6: command 0x17 with an index and the 8-byte record at 0x153b; no sync. */
void w2d_sendDiplomacyRow(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)index);
    memcpy(work + 2, gs + (uint16_t)(0x153b + index * 8), 8);
    DL7_SEND(0x17, work, 0xa);
    memset(work, 0, 0xa);
}

/* 1762:1902: command 0x18 with an index and the 0x1f-byte record at 0x811. */
void w2d_sendRuinRecord(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(index, gs, 0x811, 0x1f, 0x18, work);
}

/* 1762:1951: command 0x19 with four words. */
void w2d_ccExposeMap(int16_t a, int16_t b, int16_t c, int16_t d, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    dl7_wr16(work + 4, (uint16_t)c);
    dl7_wr16(work + 6, (uint16_t)d);
    DL7_SEND(0x19, work, 8);
    dl7_netSync();
    memset(work, 0, 8);
}

/* 1762:1997: command 0x1a with an index and the 0x2b-byte record at 0x13e3. */
void w2d_sendRecord43(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(index, gs, 0x13e3, 0x2b, 0x1a, work);
}

/* 1762:19e6: command 0x1b with an index and the 0x14-byte record at 0x183. */
void w2d_sendSideRecord(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(index, gs, 0x183, 0x14, 0x1b, work);
}

/* 1762:1a35: command 0x1c, 0x1e bytes: the side, its name (text at 0x223, 0x14 bytes a side, copied with
 * strcpy), its words at 0x543 and 0x593, and the low two bits and the next six bits of its byte at 0x5e3. */
void w2d_sendHeroRecord(int16_t side, const uint8_t *gs, uint8_t *work)
{
    const uint8_t *name = gs + (uint16_t)(0x223 + side * 0x14);
    const uint8_t bits = gs[(uint16_t)(0x5e3 + side)];
    uint16_t k = 0;
    dl7_wr16(work, (uint16_t)side);
    do
        work[2 + k] = name[k];
    while (name[k++] != 0);
    dl7_wr16(work + 0x16, dl7_rd16(gs + (uint16_t)(0x543 + 2 * side)));
    dl7_wr16(work + 0x18, dl7_rd16(gs + (uint16_t)(0x593 + 2 * side)));
    dl7_wr16(work + 0x1a, (uint16_t)(bits & 3));
    dl7_wr16(work + 0x1c, (uint16_t)((bits >> 2) & 0x3f));
    DL7_SEND(0x1c, work, 0x1e);
    dl7_netSync();
    memset(work, 0, 0x1e);
}
