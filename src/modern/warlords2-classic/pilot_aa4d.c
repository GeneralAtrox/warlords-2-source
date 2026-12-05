#include "pilot_aa4.h"

W2C_CALLEE_HOOK(int16_t, w2c_nearestCityDistanceBlocksaa4, (int16_t x, int16_t y, int16_t side))
W2C_CALLEE_HOOK(void, w2c_disbandComputerArmyBlocksaa4, (int16_t index, int16_t redraw))
W2C_CALLEE_HOOK(void, w2c_disbandStackBlocksaa4, (int16_t *list, int16_t redraw))
W2C_CALLEE_HOOK(int16_t, w2c_collectStackAtTileBlocksaa4, (int16_t x, int16_t y, int16_t *list, int16_t minMoves))
W2C_CALLEE_HOOK(int16_t, w2c_chooseRescueCityBlocksaa4, (int16_t partySize))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void sendHome(int16_t index, const uint8_t *side, const uint8_t *armies, const uint8_t *units,
                     const uint8_t *hero, const uint8_t *scan, const uint8_t *leader, int16_t *list)
{
    const uint8_t *me = armies + (uint16_t)(index * 0x16);
    int16_t x = (int16_t)word16(me, 0), y = (int16_t)word16(me, 2);
    int16_t nearest, weak = 0, party, changed = 0, regular = 0, heroes = 0, fliers = 0, span, city;

    nearest = W2C_CALL(w2c_nearestCityDistanceBlocksaa4)(x, y, (int16_t)word16(side, 0));
    if ((int8_t)me[8] < 3 || (int8_t)me[6] < 8)
        weak = 1;
    if (units[(uint16_t)((int8_t)me[4] * 6)] == 0 && weak) {
        W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(index, 1);
        return;
    }
    party = W2C_CALL(w2c_collectStackAtTileBlocksaa4)(x, y, list, 8);
    if (party == 0)
        return;
    for (int16_t i = 8; i-- > 0;) {
        if (list[i] != -1 && (int8_t)armies[(uint16_t)(list[i] * 0x16 + 7)] < 8) {
            list[i] = -1;
            changed = 1;
        }
    }
    for (int16_t i = 8; i-- > 0;) {
        const uint8_t *army;
        if (list[i] == -1)
            continue;
        army = armies + (uint16_t)(list[i] * 0x16);
        if (units[(uint16_t)((int8_t)army[4] * 6)] != 0)
            ++fliers;
        else if (army[4] == 0x1c)
            ++heroes;
        else
            ++regular;
    }
    if (fliers && heroes && regular) {
        for (int16_t i = 8; i-- > 0;) {
            const uint8_t *army;
            if (list[i] == -1)
                continue;
            army = armies + (uint16_t)(list[i] * 0x16);
            if (units[(uint16_t)((int8_t)army[4] * 6)] == 0 && army[4] != 0x1c) {
                list[i] = -1;
                changed = 1;
            }
        }
    }
    if (changed)
        W2C_CALL(w2c_markStackArmyPointersBlocks)(list);
    if (party < 2 && weak) {
        W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(index, 1);
        return;
    }
    W2C_CALL(w2c_stackMovementModeBlocks)();
    if (word16(hero, 0) != 0 || word16(hero, 2) != 0)
        span = 50;
    else
        span = (int16_t)((int8_t)me[8] / 2 * 10);
    if ((int16_t)(nearest + 10) < span)
        span = (int16_t)(nearest + 10);
    W2C_CALL(w2c_scanThisArmyLocBlocks)(span, x, y, (int16_t)word16(scan, 2), (int16_t)word16(scan, 0));
    city = W2C_CALL(w2c_chooseRescueCityBlocksaa4)(party);
    if (city == -1) {
        W2C_CALL(w2c_disbandStackBlocksaa4)(list, 1);
        return;
    }
    W2C_CALL(w2c_issueCityOrderBlocks)(list, 1, city, 0);
    W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)word16(leader, 0x12), (int16_t)word16(leader, 0x14), 0);
}

/* 1.02 5ad0:0c5b (ai_send_army_home): sends the stranded army `index` (22-byte records) home. The distance to
   the nearest city (57ea:0981) is asked first. A weak army (strength +8 below 3 or base moves +6 below 8) that
   is not a flier (unit table ds:0x45c4, six bytes a type) is removed (5ca7:015e); else the stack on its square
   is collected (623c:12c9, moves +7 at least 8), thinned (entries under 8 moves; when fliers, heroes and others
   are all present, only fliers and heroes stay) and, when thinned, marked (623c:14d3); a weak army alone is
   removed. Then the movement mode is set (1c8c:0529), a scan of span min(distance + 10, 50 with a hero selected
   (dword ds:0x5e5e), else strength / 2 * 10) is made (1555:1ab9 with ds:0x5dfc and ds:0x5dfa) and a rescue city
   chosen (5ad0:0f3c); with none the whole list is removed (5ca7:00ca), else the stack is ordered to the city
   (623c:0ae7) and marched to the leader's (ds:0x5e62) destination words +0x12 and +0x14 (1a8b:0001). All callees
   run as the original. `list` stands for the eight-word stack array of the original and ends zero. */
void w2c_sendStrandedArmyHomeBlock(int16_t index, const uint8_t *side, const uint8_t *armies, const uint8_t *units,
                                   const uint8_t *hero, const uint8_t *scan, const uint8_t *leader, int16_t *list)
{
    for (int i = 0; i < 8; ++i)
        list[i] = 0;
    sendHome(index, side, armies, units, hero, scan, leader, list);
    for (int i = 0; i < 8; ++i)
        list[i] = 0;
}
