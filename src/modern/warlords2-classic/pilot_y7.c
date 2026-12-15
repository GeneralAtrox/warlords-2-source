#include <string.h>
#include "pilot_y.h"
#include "image_bridge_g5.h"
W2C_CALLEE(int16_t, w2c_gameTurnNumberBlocks, (void));

W2C_CALLEE(int16_t, w2c_cityAtTileBlocks, (int16_t x, int16_t y));
W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));
W2C_CALLEE(int16_t, w2c_armiesAtTileBlocksy, (int16_t x, int16_t y, int16_t *count));
W2C_CALLEE(void, w2c_armytypeLookupBlocksy, (int16_t type, uint8_t *dest));
W2C_CALLEE(void, w2c_hiddenMapUpdateBlocksy, (void));
W2C_CALLEE(int16_t, w2c_planCityCheckBlocksy, (int16_t city));

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 649c:016b (city_make_ruins): the city standing at (x, y) (cityAt, an original callee) becomes neutral (owner byte
   +0x15 and byte +0x2f = 15) and its four map tiles get the ruin pictures, 0xa0 + 2 * old owner (+0x10 below, +1 right,
   +0x11 both) in their first bytes; its vector flag (+0x31) is cleared, and every city vectored at it (flag set,
   target x and y words +0x33, +0x35 equal to its position) loses its production (+0x2d = 0, +0x2c = 0xff, vector
   cleared). Returns the city's index. */
int16_t w2c_makeCityRuinsBlock(int16_t x, int16_t y, const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles)
{
    int16_t si = W2C_CALL(w2c_cityAtTileBlocks)(x, y);
    uint8_t *c = cities + (uint16_t)(si * 0x41);
    int16_t ruin = (int16_t)((int8_t)c[0x15] * 2 + 0xa0);
    int16_t cx = (int16_t)rd(c, 0), di = (int16_t)rd(c, 2);
    c[0x15] = 0xf;
    c[0x2f] = 0xf;
    uint16_t at = (uint16_t)(di * 0xe0 + cx * 2);
    tiles[at] = (uint8_t)ruin;
    tiles[(uint16_t)(at + 0xe0)] = (uint8_t)(ruin + 0x10);
    tiles[(uint16_t)(at + 2)] = (uint8_t)(ruin + 1);
    tiles[(uint16_t)(at + 0xe2)] = (uint8_t)(ruin + 0x11);
    if (rd(c, 0x31) != 0)
        wr(c, 0x31, 0);
    for (int16_t i = 0; (int16_t)rd(cityCount, 0) > i; ++i) {
        uint8_t *o = cities + (uint16_t)(i * 0x41);
        if (rd(o, 0x31) == 0)
            continue;
        if (rd(o, 0x33) != rd(c, 0) || rd(o, 0x35) != rd(c, 2))
            continue;
        o[0x2d] = 0;
        wr(o, 0x35, 0);
        wr(o, 0x33, 0);
        wr(o, 0x31, 0);
        o[0x2c] = 0xff;
    }
    return si;
}

/* 1.02 6536:12e6 (create_ally_army): an army of `type` for the current side near (x, y): up to 10 tries, moving by
   dice(1, 3, -2) in each direction after a failed one, at a tile with fewer than 8 armies that either belongs to the
   side (low nibble of the tile's second byte) or has none. Its record (allocateArmy) gets the position, type, side,
   strength bytes +6, +7 and +8 from the type's description (armytypeLookup, bytes 0x1c and 0x16), zeros in +9..+0xb,
   the tile flag, and the tile takes the side in its low nibble. Null after 10 failed tries. */
uint8_t *w2c_createAllyArmyBlock(int16_t type, int16_t x, int16_t y, const uint8_t *side, uint8_t *tiles,
                                 uint8_t *armies, uint8_t *armyCount, uint8_t *scratch)
{
    uint8_t info[0x3e], saved[0x3e];
    int16_t tries = 10, count;
    /* The original reads the type row into a stack array; here the 0x3e-byte scratch block takes it and is put back. */
    memcpy(saved, scratch, sizeof saved);
    W2C_CALL(w2c_armytypeLookupBlocksy)(type, scratch);
    memcpy(info, scratch, sizeof info);
    memcpy(scratch, saved, sizeof saved);
    for (;;) {
        W2C_CALL(w2c_armiesAtTileBlocksy)(x, y, &count);
        if (count < 8 && ((tiles[(uint16_t)(y * 0xe0 + x * 2 + 1)] & 0xf) == rd(side, 0) || count == 0))
            break;
        x = (int16_t)(x + W2C_CALL(w2c_diceBlocks)(1, 3, -2));
        y = (int16_t)(y + W2C_CALL(w2c_diceBlocks)(1, 3, -2));
        if (--tries == 0)
            return NULL;
    }
    uint8_t *rec = w2c_allocateArmyBlock(armies, armyCount, side);
    if (rec == NULL)
        return NULL;
    wr(rec, 0, (uint16_t)x);
    wr(rec, 2, (uint16_t)y);
    rec[4] = (uint8_t)type;
    rec[5] = side[0];
    rec[6] = info[0x1c];
    rec[7] = info[0x1c];
    rec[8] = info[0x16];
    rec[9] = 0;
    rec[0xa] = 0;
    rec[0xb] = 0;
    w2c_markArmyTileBlock(rec, tiles);
    uint8_t *t = &tiles[(uint16_t)(y * 0xe0 + x * 2 + 1)];
    *t = (uint8_t)((*t & 0xf0) | (rd(side, 0) & 0xf));
    return rec;
}

#ifdef W2C_COMPARE
uint32_t w2c_createAllyArmyBlockFar(int16_t type, int16_t x, int16_t y, const uint8_t *side, uint8_t *tiles,
                                    uint8_t *armies, uint8_t *armyCount, uint8_t *scratch)
{
    uint8_t *rec = w2c_createAllyArmyBlock(type, x, y, side, tiles, armies, armyCount, scratch);
    return rec ? (0x1e1du << 16) | (uint32_t)(0x8880 + (rec - armies)) : 0;
}
#endif

/* 1.02 5db9:06d4 (ai_production): runs the live w2c_computerProduction for the side at 3c04:0x110 (the AI record is
   that side's). The city records start at 3c04:0x157d; low and high are the income and upkeep words (ds:0x5dca,
   0x5dda), turn the neutral-level word at 3c04:0x11a; the game turn is the original's (8065:225b, an original
   callee). terrain, classes and links serve the hidden-map review, recs the army-type records the flier purchase
   searches. */
void w2c_computerProductionBlock(const uint8_t *hidden, const uint8_t *cityCount, uint8_t *cities,
                                 const uint8_t *side, uint8_t *sides, uint8_t *ai, const uint8_t *low,
                                 const uint8_t *high, const uint8_t *turn, const uint8_t *enhanced,
                                 const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                                 const uint8_t *movementWeight, const uint8_t *terrain, const uint8_t *classes,
                                 const uint8_t *links, const uint8_t *recs)
{
    W2cG5 *g = w2c_g5Reset();
    int me = (int)rd(side, 0) & 7;
    int count = (int)rd(cityCount, 0);
    (void)timeWeight;
    (void)strengthWeight;
    (void)movementWeight;
    w2c_g5CitiesRaw(g, cities, 100);
    g->b->rules.city_count = (int16_t)(count > 100 ? 100 : count);
    w2c_g5LinksIn(g, links);
    w2c_g5CityTiles(g, terrain);
    memcpy(g->b->classes, classes, 16);
    w2c_g5GoldIn(g, sides, 8);
    memcpy(g->b->traits, traits, 174);
    w2c_g5WordsIn(g->b->turn.enhanced, enhanced, 8);
    w2c_g5WordsIn(g->b->turn.economy.income, low, 8);
    w2c_g5WordsIn(g->b->turn.economy.upkeep, high, 8);
    w2c_g5PlayerIn(g, me, ai);
    g->ai.unit_records = recs;
    g->b->rules.current_side = me;
    g->b->rules.hidden_map = rd(hidden, 0) != 0;
    g->b->turn.neutral_level = (int16_t)rd(turn, 0);
    g->b->turn.round = (uint16_t)W2C_CALL(w2c_gameTurnNumberBlocks)();
    w2c_computerProduction(&g->b->turn);
    w2c_g5PlayerOut(g, me, ai);
    w2c_g5CitiesRawOut(g, cities);
    w2c_g5GoldOut(g, sides, 8);
}
