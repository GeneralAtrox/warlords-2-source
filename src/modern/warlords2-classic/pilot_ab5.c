#include "pilot_ab5.h"
#include "pilot_l.h"
#include "pilot_p.h"
#include "pilot_r.h"

#include <string.h>

W2C_CALLEE_HOOK(int16_t, w2c_cityVisibleAb5, (int16_t mode, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_eliminateSidesAb5, (void))
W2C_CALLEE_HOOK(void, w2c_endGameCheckAb5, (void))
W2C_CALLEE_HOOK(void, w2c_neutralProductionAb5, (void))
W2C_CALLEE_HOOK(void, w2c_writeHistoryAb5, (void))
W2C_CALLEE_HOOK(void, w2c_drawTurnStripAb5, (int16_t flag))

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

void w2c_setTurnOrderBlock(W2cRandom *r, const uint8_t *randomOrder, uint8_t *order)
{
    int16_t i;
    for (i = 0; i < 8; i++)
        wr(order, (uint32_t)(i * 2), (uint16_t)i);
    if (rd(randomOrder, 0) != 0) {
        for (i = 0; i < 0x14; i++) {
            int16_t a = W2C_ROLL(r, 1, 8, -1);
            int16_t b = W2C_ROLL(r, 1, 8, -1);
            uint16_t held = rd(order, (uint32_t)(b * 2));
            wr(order, (uint32_t)(b * 2), rd(order, (uint32_t)(a * 2)));
            wr(order, (uint32_t)(a * 2), held);
        }
    }
    wr(order, 0x10, 0);
}

/* 1.02 8065:17f6 (next_side): moves to the next side in the turn order that is still in the game. When the order
   ran out last time (newRound), a new round starts first: the round counter (3c04:0x135) goes up, the order is
   made again, then eliminated sides, the end of the game, the 63f5:0034 stub, neutral production, the history
   file and the turn strip (flag 1) run as original callees. Reaching the end of the order (index above 7) sets
   newRound for the next call. currentSide is 3c04:0x110, newRound 0x118, round 0x135, active the eight words at
   0x137, order the 18 bytes at 0x163 (eight order words, then the index word at 0x173).
   Checked on 1.02 for every path except the round start: draw_turn_strip faults in the checker (its graphics
   context is not modelled), so that branch is proven only by reading. */
void w2c_nextSideBlock(W2cRandom *r, const uint8_t *randomOrder, uint8_t *currentSide, uint8_t *newRound,
                       uint8_t *round, const uint8_t *active, uint8_t *order)
{
    int16_t found = 0;
    while (!found) {
        if (rd(newRound, 0) != 0) {
            wr(round, 0, (uint16_t)(rd(round, 0) + 1));
            w2c_setTurnOrderBlock(r, randomOrder, order);
            wr(newRound, 0, 0);
            W2C_CALL(w2c_eliminateSidesAb5)();
            W2C_CALL(w2c_endGameCheckAb5)();
            w2c_emptyStub63f5();
            W2C_CALL(w2c_neutralProductionAb5)();
            W2C_CALL(w2c_writeHistoryAb5)();
            W2C_CALL(w2c_drawTurnStripAb5)(1);
        }
        wr(currentSide, 0, rd(order, (uint32_t)((int16_t)rd(order, 0x10) * 2)));
        wr(order, 0x10, (uint16_t)(rd(order, 0x10) + 1));
        if ((int16_t)rd(order, 0x10) > 7)
            wr(newRound, 0, 1);
        if (rd(active, (uint32_t)((int16_t)rd(currentSide, 0) * 2)) != 0)
            found = 1;
    }
}

/* 1.02 828e:0000 (refresh_map_owners): rebuilds the owner and occupied flags in the second byte of each map cell
   (2 bytes a cell, 0xe0 a row, 112 by 156 cells). Every cell keeps its top three bits and gets owner 0xf with
   bit 4 clear. Each army from the last down (22-byte records at 2e1d:0x8880, count 3c04:0x181) with a
   non-negative y sets bit 4 on its cell and puts its low nibble of byte +5 there as owner. Each city that is not
   owner 0xf (65-byte records at 3c04:0x157d, count 0x157b, x +0, y +2, owner +0x15) puts its owner in the low
   nibble of all four cells of its 2x2 footprint. Last, bit 5 is cleared on every cell whose bit 4 is clear. */
void w2c_refreshMapOwnersBlock(const uint8_t *armyCount, const uint8_t *armies, const uint8_t *cityCount,
                               const uint8_t *cities, uint8_t *map)
{
    uint16_t n, x, y;
    for (x = 0; x < 0x70; x++)
        for (y = 0; y < 0x9c; y++) {
            uint16_t at = (uint16_t)(y * 0xe0 + x * 2 + 1);
            map[at] = (uint8_t)((map[at] & 0xe0) | 0x0f);
        }
    for (n = rd(armyCount, 0); n != 0;) {
        const uint8_t *a;
        uint16_t at;
        n--;
        a = armies + (uint16_t)(n * 0x16);
        if ((int16_t)rd(a, 2) < 0)
            continue;
        at = (uint16_t)((int16_t)rd(a, 2) * 0xe0 + rd(a, 0) * 2 + 1);
        map[at] |= 0x10;
        map[at] = (uint8_t)((map[at] & 0xf0) | (a[5] & 0x0f));
    }
    for (n = rd(cityCount, 0); n != 0;) {
        const uint8_t *c;
        uint16_t at;
        uint8_t owner;
        n--;
        c = cities + (uint16_t)(n * 0x41);
        owner = c[0x15];
        if (owner == 0x0f)
            continue;
        at = (uint16_t)(rd(c, 2) * 0xe0 + rd(c, 0) * 2 + 1);
        owner &= 0x0f;
        map[at] = (uint8_t)((map[at] & 0xf0) | owner);
        map[(uint16_t)(at + 0xe0)] = (uint8_t)((map[(uint16_t)(at + 0xe0)] & 0xf0) | owner);
        map[(uint16_t)(at + 2)] = (uint8_t)((map[(uint16_t)(at + 2)] & 0xf0) | owner);
        map[(uint16_t)(at + 0xe2)] = (uint8_t)((map[(uint16_t)(at + 0xe2)] & 0xf0) | owner);
    }
    for (x = 0; x < 0x70; x++)
        for (y = 0; y < 0x9c; y++) {
            uint16_t at = (uint16_t)(y * 0xe0 + x * 2 + 1);
            if ((map[at] & 0x20) != 0 && (map[at] & 0x10) == 0)
                map[at] &= 0xdf;
        }
}

/* 1.02 828e:04fa (nearest_city): the index of the city nearest (x, y) by map distance (best under 1000), or -1.
   owner 14 accepts any owner; otherwise the city's owner byte (+0x15, taken as signed) must equal owner. When the
   hidden-map option (3c04:0x124) and visibleOnly are both set, a city counts only if one of its four footprint
   cells is visible (original callee 8611:15ff with mode 1). Ties keep the earlier city. */
int16_t w2c_getNearestCityAtBlock(int16_t x, int16_t y, int16_t owner, int16_t visibleOnly,
                                  const uint8_t *hiddenMap, const uint8_t *cityCount, const uint8_t *cities)
{
    int16_t best = -1, bestDistance = 1000, i;
    for (i = 0; i < (int16_t)rd(cityCount, 0); i++) {
        const uint8_t *c = cities + (uint16_t)(i * 0x41);
        int16_t cx = (int16_t)rd(c, 0), cy = (int16_t)rd(c, 2), d;
        if (rd(hiddenMap, 0) != 0 && visibleOnly != 0) {
            if (!W2C_CALL(w2c_cityVisibleAb5)(1, cx, cy) && !W2C_CALL(w2c_cityVisibleAb5)(1, (int16_t)(cx + 1), cy) &&
                !W2C_CALL(w2c_cityVisibleAb5)(1, cx, (int16_t)(cy + 1)) &&
                !W2C_CALL(w2c_cityVisibleAb5)(1, (int16_t)(cx + 1), (int16_t)(cy + 1)))
                continue;
        }
        d = w2c_mapDistance(x, y, cx, cy);
        if (d < bestDistance && (owner == 0xe || (int16_t)(int8_t)c[0x15] == owner)) {
            bestDistance = d;
            best = i;
        }
    }
    return best;
}
