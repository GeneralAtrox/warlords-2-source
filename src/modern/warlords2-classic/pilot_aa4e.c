#include "pilot_aa4.h"

W2C_CALLEE_HOOK(int16_t, w2c_findRuinAllySearchBlocksaa4, (int16_t army, int16_t *x, int16_t *y, int16_t *priority,
                                                           int16_t *nearX, int16_t *nearY))
W2C_CALLEE_HOOK(int16_t, w2c_findScoutAssaultBlocksaa4, (int16_t army, int16_t x, int16_t y))
W2C_CALLEE_HOOK(int16_t, w2c_visitScoutTempleBlocksaa4, (int16_t army, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_marchScoutBlocksaa4, (int16_t army, int16_t x, int16_t y))
W2C_CALLEE_HOOK(int16_t, w2c_pickNearbyCitySiteBlocksaa4, (int16_t army, int16_t *x, int16_t *y))
W2C_CALLEE_HOOK(int16_t, w2c_unreservedNeutralBlocksaa4, (int16_t city, uint8_t *reservations))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void run(int16_t army, int16_t city, uint8_t *armies, const uint8_t *cities, const uint8_t *units,
                int16_t *loc)
{
    uint8_t *me = armies + (uint16_t)(army * 0x16);
    uint8_t *reservations = (uint8_t *)(loc + 8);
    int16_t *x = loc, *y = loc + 1, *priority = loc + 2, *nearX = loc + 3, *nearY = loc + 4;
    int16_t target;

    if (W2C_CALL(w2c_findRuinAllySearchBlocksaa4)(army, x, y, priority, nearX, nearY) != 0) {
        if (*priority == 1) {
            if (W2C_CALL(w2c_findScoutAssaultBlocksaa4)(army, *nearX, *nearY) != 0)
                return;
        } else if (*priority == 2) {
            if (W2C_CALL(w2c_visitScoutTempleBlocksaa4)(army, *nearX, *nearY) != 0)
                return;
        } else if (*priority != 0) {
            return;
        }
        W2C_CALL(w2c_marchScoutBlocksaa4)(army, *x, *y);
        return;
    }
    if (units[(uint16_t)((int8_t)me[4] * 6)] != 0 && W2C_CALL(w2c_pickNearbyCitySiteBlocksaa4)(army, x, y) != 0) {
        W2C_CALL(w2c_marchScoutBlocksaa4)(army, *x, *y);
        return;
    }
    for (int i = 0; i < 100; ++i)
        reservations[i] = 0;
    if (city != -1) {
        target = W2C_CALL(w2c_unreservedNeutralBlocksaa4)(city, reservations);
        if (target != 0xff) {
            uint16_t record = (uint16_t)(2 + target * 0x41);
            W2C_CALL(w2c_marchScoutBlocksaa4)(army, (int16_t)word16(cities, record),
                                              (int16_t)word16(cities, (uint16_t)(record + 2)));
            return;
        }
    }
    me[0xe] &= 0xf0;
    me[0xf] &= 1;
    me[0xc] &= 0xdf;
    me[0x14] = me[0x15] = 0xff;
    me[0x12] = me[0x13] = 0xff;
    me[0x11] = 0;
}

/* 1.02 57ea:0f46 (ai_update_unit_orders): moves the scout `army` (22-byte records) one step. The scouting
   search (57ea:177f) gives a destination x, y, a priority and a nearby point. Priority 1 first tries an assault
   city near the point (57ea:10a8) and priority 2 a temple (57ea:12eb); when those do not apply, or the priority
   is 0, the scout marches to the destination (57ea:1581). Other priorities do nothing. With no search result a
   flier asks for a nearby city site (57ea:164e) and marches there; otherwise, when `city` is not -1, the first
   unreserved neutral city (57ea:0935, the 100-byte table starts clear) is the destination. With nothing found
   the army's orders are cleared (+0xe high nibble kept, +0xf bit 0 kept, +0xc bit 5 off, destination +0x12 and
   +0x14 and +0x11 reset). All callees run as the original; `scratch` (0x80 words) stands for the stack locals
   (x, y, priority, nearby x and y, then the reservations from word 8) and ends zero. */
void w2c_sendRuinScoutBlock(int16_t army, int16_t city, uint8_t *armies, const uint8_t *cities, const uint8_t *units,
                            int16_t *scratch)
{
    for (int i = 0; i < 0x40; ++i)
        scratch[i] = 0;
    run(army, city, armies, cities, units, scratch);
    for (int i = 0; i < 0x40; ++i)
        scratch[i] = 0;
}
