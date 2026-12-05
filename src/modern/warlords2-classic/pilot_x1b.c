#include "pilot_x1.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* The movement byte of an army (+7) after the cost: 0 when the cost is above it, else the byte minus the low byte of
   the cost. */
static uint8_t movesAfter(uint8_t current, uint16_t loss)
{
    if ((int16_t)((int8_t)current - (int16_t)loss) < 0)
        return 0;
    return (uint8_t)(current - (uint8_t)loss);
}

/* 1.02 67cc:0522 (move_attackers_to_target): the attackers move onto the target tile (x, y).
   1) Unless the leader (far pointer ds:0x5e62) has flag 0x1000 in its word +0xc, and when the map byte at
      2e1d:y*0xe0+x*2 is of kind 2 or 3 in the table at 3c04:0x710 and the word ds:0x5dfc is not 2: every member
      (the eight far pointers from ds:0x5e3e, null ones skipped) whose type (+4) has a zero first byte in the
      six-byte table at ds:0x45c4 and that carries no flight items (66d4:08b4) gets flag 0x1000 and +7 = 0;
      then ds:0x5e00 = 0.
   2) With the group flag ds:0x2bda set, ds:0x5e00 falls by the word ds:0x4160 (not below 0), and each member is
      put on (x, y) with +0x12 = +0x14 = 0xffff and its +7 reduced the same way; without it the leader alone.
   3) Unless viewX is -1, the view window at 3c04:0x175 (y min), 0x177 (x min), 0x179 (y max), 0x17b (x max) and
      centre 0x17d / 0x17f is re-centred on (viewX, viewY) with a margin of 4, when that point is outside it, or
      moved one step toward (x, y) inside it. */
void w2c_enterLandBattleBlock(int16_t x, int16_t y, int16_t viewX, int16_t viewY, const uint8_t *groupFlag,
                              const uint8_t *loss, const uint8_t *modeWord, uint8_t *moves,
                              const uint8_t *capTable, const uint8_t *tileKinds, const uint8_t *map,
                              uint8_t *view, uint8_t *leader, uint8_t *m0, uint8_t *m1, uint8_t *m2, uint8_t *m3,
                              uint8_t *m4, uint8_t *m5, uint8_t *m6, uint8_t *m7, const uint8_t *itemCount,
                              const uint8_t *itemIds, const uint8_t *items)
{
    uint8_t *members[8] = {m0, m1, m2, m3, m4, m5, m6, m7};
    int16_t lossWord = (int16_t)word16(loss, 0);

    if (!(word16(leader, 0xc) & 0x1000)) {
        uint8_t kind = tileKinds[map[(uint16_t)((uint16_t)(y * 0xe0) + (uint16_t)(x * 2))]];
        if ((kind == 3 || kind == 2) && word16(modeWord, 0) != 2) {
            for (int16_t i = 0; i < 8; i++) {
                uint8_t *a = members[i];
                if (a == NULL || capTable[(uint16_t)((int8_t)a[4] * 6)] != 0)
                    continue;
                if (w2c_heroFlightItemsBlock(a, itemCount, itemIds, items) != 0)
                    continue;
                put16(a, 0xc, (uint16_t)(word16(a, 0xc) | 0x1000));
                a[7] = 0;
            }
            put16(moves, 0, 0);
        }
    }
    if (word16(groupFlag, 0) != 0) {
        int16_t left = (int16_t)(word16(moves, 0) - (uint16_t)lossWord);
        put16(moves, 0, left < 0 ? 0 : (uint16_t)left);
        for (int16_t i = 7; i >= 0; i--) {
            uint8_t *a = members[i];
            if (a == NULL)
                continue;
            put16(a, 0, (uint16_t)x);
            put16(a, 2, (uint16_t)y);
            put16(a, 0x12, 0xffff);
            put16(a, 0x14, 0xffff);
            a[7] = movesAfter(a[7], (uint16_t)lossWord);
        }
    } else {
        leader[7] = movesAfter(leader[7], (uint16_t)lossWord);
        put16(leader, 0, (uint16_t)x);
        put16(leader, 2, (uint16_t)y);
        put16(leader, 0x12, 0xffff);
        put16(leader, 0x14, 0xffff);
    }
    if (viewX == -1)
        return;
    int16_t yMin = (int16_t)word16(view, 0), xMin = (int16_t)word16(view, 2);
    int16_t yMax = (int16_t)word16(view, 4), xMax = (int16_t)word16(view, 6);
    int16_t cx = (int16_t)word16(view, 8), cy = (int16_t)word16(view, 10);

    if (!(xMin < viewX && xMax > viewX && yMin < viewY && yMax > viewY)) {
        cx = viewX;
        cy = viewY;
        yMin = viewY - 4 < 0 ? 0 : (int16_t)(viewY - 4);
        xMin = viewX - 4 < 0 ? 0 : (int16_t)(viewX - 4);
        xMax = viewX + 4 > 0x70 ? 0x70 : (int16_t)(viewX + 4);
        yMax = viewY + 4 > 0x9c ? 0x9c : (int16_t)(viewY + 4);
    } else {
        if (x > viewX && cx + 1 < x && xMax < 0x6f) {
            cx++;
            xMin++;
            xMax++;
        }
        if (x < viewX && cx > x && xMin > 0) {
            cx--;
            xMin--;
            xMax--;
        }
        if (y > viewY && cy + 1 < y && yMax < 0x9b) {
            cy++;
            yMin++;
            yMax++;
        }
        if (y < viewY && cy > y && yMin > 0) {
            cy--;
            yMin--;
            yMax--;
        }
    }
    put16(view, 0, (uint16_t)yMin);
    put16(view, 2, (uint16_t)xMin);
    put16(view, 4, (uint16_t)yMax);
    put16(view, 6, (uint16_t)xMax);
    put16(view, 8, (uint16_t)cx);
    put16(view, 10, (uint16_t)cy);
}
