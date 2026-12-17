#include "dlane7.h"

/* Deluxe 2.2.4 segment 1762, command senders 0x1d to 0x2d (see dlane7_net.c). */

/* 1762:1ac9: command 0x1d with two words. */
void w2d_ccAdjustGold(int16_t a, int16_t b, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    DL7_SEND(0x1d, work, 4);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:1b03: command 0x1e with two words; no sync. */
void w2d_sendSideStatAdd(int16_t a, int16_t b, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    DL7_SEND(0x1e, work, 4);
    memset(work, 0, 4);
}

/* 1762:1b28: command 0x1f with the army's index and a word; no sync. */
void w2d_sendHeroStatAdd(uint16_t army, int16_t value, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)dl7_armyIndex(army));
    dl7_wr16(work + 2, (uint16_t)value);
    DL7_SEND(0x1f, work, 4);
    memset(work, 0, 4);
}

/* 1762:1b6c: command 0x20 with two words. The original also rolls _xDice(1, 25) and keeps the roll plus 25 in
 * a third word of its payload, which it does not send (size 4). */
void w2d_sendCityLootReward(int16_t a, int16_t b, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    W2D_CALL(w2d_l7_dice)(1, 0x19, 0);
    DL7_SEND(0x20, work, 4);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:1bba: command 0x22. */
void w2d_sendRedrawStackPanel(void)
{
    DL7_SEND(0x22, NULL, 0);
    dl7_netSync();
}

/* 1762:1be4: command 0x23. */
void w2d_sendRefreshStatusPanel(void)
{
    DL7_SEND(0x23, NULL, 0);
    dl7_netSync();
}

/* 1762:1c0e: command 0x24 with three words. */
void w2d_sendSetTileOwner(int16_t a, int16_t b, int16_t c, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    dl7_wr16(work + 4, (uint16_t)c);
    DL7_SEND(0x24, work, 6);
    dl7_netSync();
    memset(work, 0, 6);
}

/* 1762:1c4e: command 0x25 with two words. */
void w2d_sendSetTileFlag10(int16_t a, int16_t b, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    DL7_SEND(0x25, work, 4);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:1c88: command 0x26 with two words. */
void w2d_sendSetTileFlag40(int16_t a, int16_t b, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)a);
    dl7_wr16(work + 2, (uint16_t)b);
    DL7_SEND(0x26, work, 4);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:1cc2: command 0x27 with a city's index ((offset - 0x157d) / 0x41 of its far pointer) and a word. */
void w2d_sendCityMapOwner(uint16_t city, int16_t value, uint8_t *work)
{
    dl7_wr16(work, (uint16_t)(((int32_t)city - DL7_GS_CITY) / DL7_CITY_SIZE));
    dl7_wr16(work + 2, (uint16_t)value);
    DL7_SEND(0x27, work, 4);
    dl7_netSync();
    memset(work, 0, 4);
}

/* 1762:1d13: b77b:01df, then command 0x28; no sync. */
void w2d_sendRefreshAllPanels(void)
{
    W2D_CALL(w2d_l7_b77b01df)();
    DL7_SEND(0x28, NULL, 0);
}

/* 1762:1d2d: b77b:0313, then command 0x29; no sync. */
void w2d_sendResetSelectionUi(void)
{
    W2D_CALL(w2d_l7_b77b0313)();
    DL7_SEND(0x29, NULL, 0);
}

/* 1762:1d47: sends a side's 0x42c-byte record (the far pointer 654d:0699 returns; plan is that record): command
 * 0x2a with the side, then command 0x2b once per 200-byte piece: this player's number, the piece's size, its
 * number and 200 data bytes (the last piece leaves the previous piece's bytes after its own). */
void w2d_sendSetupRecordChunks(int16_t side, const uint8_t *plan, uint8_t *work)
{
    int32_t done, size;
    int16_t piece = 0;
    W2D_CALL(w2d_l7_sidePlan)(side);
    dl7_wr16(work, (uint16_t)side);
    DL7_SEND(0x2a, work, 2);
    dl7_netSync();
    dl7_wr16(work, (uint16_t)W2D_CALL(w2d_l7_myNumber)());
    for (done = 0; done < 0x42c; done += 200) {
        size = 0x42c - done < 200 ? 0x42c - done : 200;
        dl7_wr16(work + 4, (uint16_t)piece);
        dl7_wr16(work + 2, (uint16_t)size);
        memcpy(work + 6, plan + done, (size_t)size);
        DL7_SEND(0x2b, work, 0xce);
        dl7_netSync();
        piece++;
    }
    memset(work, 0, 0xce);
}

/* 1762:1e3a: command 0x2c with an index and the 0x50-byte record at 0x1163. */
void w2d_sendSideText80(int16_t index, const uint8_t *gs, uint8_t *work)
{
    dl7_sendRecord(index, gs, 0x1163, 0x50, 0x2c, work);
}

/* 1762:1e8b: command 0x2d with the side and the last 0x70 bytes (from 0x3bc) of its 654d:0699 record. */
void w2d_sendSetupRecordTail(int16_t side, const uint8_t *plan, uint8_t *work)
{
    W2D_CALL(w2d_l7_sidePlan)(side);
    dl7_wr16(work, (uint16_t)side);
    memcpy(work + 2, plan + 0x3bc, 0x70);
    DL7_SEND(0x2d, work, 0x72);
    dl7_netSync();
    memset(work, 0, 0x72);
}
