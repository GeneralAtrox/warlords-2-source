#include "pilot_ab5.h"
#include "pilot_l.h"
#include "pilot_p.h"
#include "pilot_r.h"

#include <string.h>
#include "image_bridge.h"
#include "turn.h"

W2C_CALLEE_HOOK(int16_t, w2c_cityVisibleAb5, (int16_t mode, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_eliminateSidesAb5, (void))
W2C_CALLEE_HOOK(void, w2c_endGameCheckAb5, (void))
W2C_CALLEE_HOOK(void, w2c_neutralProductionAb5, (void))
W2C_CALLEE_HOOK(void, w2c_writeHistoryAb5, (void))
W2C_CALLEE_HOOK(void, w2c_drawTurnStripAb5, (int16_t flag))

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }
static W2cRandom *turnRandom;

static int16_t rollSide(W2cTurn *turn, W2cTurnEvent event, int16_t faces)
{
    (void)turn;
    return event == W2C_ROLL_SIDE ? W2C_ROLL(turnRandom, 1, faces, -1) : 0;
}

void w2c_setTurnOrderBlock(W2cRandom *r, const uint8_t *randomOrder, uint8_t *order)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeWords8(b->turn.order, order);
    b->turn.order_index = w2c_bridgeWord(order, 0x10);
    b->turn.random_order = w2c_bridgeWord(randomOrder, 0);
    b->turn.service = rollSide;
    turnRandom = r;
    w2c_setTurnOrder(&b->turn);
    w2c_bridgePutWords8(order, b->turn.order);
    w2c_bridgePut(order, 0x10, b->turn.order_index);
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
            w2c_noopNextSideHook();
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
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cityCount, 0), cities);
    w2c_bridgeTilesIn(b, map, W2C_GAME_CELLS);
    w2c_refreshMapOwners(&b->world);
    w2c_bridgeTilesOut(b, map, W2C_GAME_CELLS);
}

/* 1.02 828e:04fa (nearest_city): the index of the city nearest (x, y) by map distance (best under 1000), or -1.
   owner 14 accepts any owner; otherwise the city's owner byte (+0x15, taken as signed) must equal owner. When the
   hidden-map option (3c04:0x124) and visibleOnly are both set, a city counts only if one of its four footprint
   cells is visible (original callee 8611:15ff with mode 1). Ties keep the earlier city. */
static int cornerSeen(W2cSelection *selection, W2cPoint corner)
{
    (void)selection;
    return W2C_CALL(w2c_cityVisibleAb5)(1, corner.x, corner.y);
}

int16_t w2c_getNearestCityAtBlock(int16_t x, int16_t y, int16_t owner, int16_t visibleOnly,
                                  const uint8_t *hiddenMap, const uint8_t *cityCount, const uint8_t *cities)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint origin;
    origin.x = x;
    origin.y = y;
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cityCount, 0), cities);
    b->rules.hidden_map = w2c_bridgeWord(hiddenMap, 0);
    b->selection.tile_visible = cornerSeen;
    return w2c_getNearestCityAt(&b->turn, origin, owner, visibleOnly);
}
