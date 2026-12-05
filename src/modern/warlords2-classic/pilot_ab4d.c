#include "pilot_ab4.h"

static uint16_t w16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void p16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 79fa:0000 (FUN_79fa_0000, the start of a new world): resets the turn state (3c04:0x118 = 0, 0x15d = 0, round
   0x135 = 1, army count 0x181 = 10, 0x157 = 0); counts the human sides (type word 0 in 3c04:0xd0); each side's
   word at 3c04:0x147 becomes 1, or 0 when the game has a human side (0x124 set) - and ds:0x16a6 is set when
   exactly one is human - and a side that is not active (word 0x137) loses its gold (word 0 of its 0x14-byte
   record at 0x185). Then it runs the site setup, empties the 1000 army records (owner +5 = 0xff, x and y = -1),
   clears the selection pointers (ds:0x5e5e, 0x5e62) and the eight group pointers (ds:0x5e3e), builds the
   army move flags, runs the capital, map and garrison set-up, centres the view on the first human side (or the
   current one) clamped to 4..0x6b by 4..0x97 with a 4-tile margin (words 0x175..0x17f), clears bit 5 of every
   tile's second byte (terrain map) and bit 6 of every flag byte (112 by 156), runs the file step, gives each
   side a 1d8 roll in ds:0x10e3 (+0x190 for a computer side when 0x116 is set) and finishes with diplomacy.
   types is 3c04:0xd0, st the block 3c04:0x110 (0x118 bytes).
   NOT PROVEN: the original's callees (random sites, capitals, garrisons) need a generated map and run far past
   the checker's reach (over 3M instructions at about 50k a second per case). */
void w2c_startNewWorldBlock(W2cRandom *r, const uint8_t *types, uint8_t *st, uint8_t *armies, uint8_t *terrain,
                            uint8_t *flags, uint8_t *selection, uint8_t *groups, uint8_t *rolls, uint8_t *oneHuman,
                            uint8_t *moveFlags, uint8_t **typeHandle, uint8_t **typePointer)
{
#define S(abs) ((abs) - 0x110)
    int16_t humans = 0, active = 1, si, cx, x, view;

    p16(st, S(0x118), 0);
    p16(st, S(0x15d), 0);
    p16(st, S(0x135), 1);
    p16(st, S(0x181), 10);
    p16(st, S(0x157), 0);
    for (si = 0; si < 8; si++)
        if (w16(types, (uint16_t)(si * 2)) == 0)
            humans++;
    if (w16(st, S(0x124)) != 0 && humans >= 1)
        active = 0;
    if (w16(st, S(0x124)) != 0 && humans == 1)
        p16(oneHuman, 0, 1);
    for (si = 0; si < 8; si++) {
        p16(st, (uint16_t)(S(0x147) + si * 2), (uint16_t)active);
        if (w16(st, (uint16_t)(S(0x137) + si * 2)) == 0)
            p16(st, (uint16_t)(S(0x185) + si * 0x14), 0);
    }
    W2C_CALL(w2c_setupRandomSitesBlocksab4)();
    for (si = 0x3e8; si != 0;) {
        si--;
        armies[si * 0x16 + 5] = 0xff;
        p16(armies, (uint16_t)(si * 0x16), 0xffff);
        p16(armies, (uint16_t)(si * 0x16 + 2), 0xffff);
    }
    for (si = 0; si < 8; si++)
        selection[si] = 0;
    for (si = 0; si < 8; si++) {
        p16(groups, (uint16_t)(si * 4 + 2), 0);
        p16(groups, (uint16_t)(si * 4), 0);
    }
    w2c_buildArmyMoveFlagsBlock(moveFlags, typeHandle, typePointer);
    W2C_CALL(w2c_setupCapitalsBlocksab4)();
    W2C_CALL(w2c_newWorldStepABlocksab4)();
    W2C_CALL(w2c_newWorldStepBBlocksab4)();
    W2C_CALL(w2c_newWorldStepCBlocksab4)();
    W2C_CALL(w2c_setupGarrisonsBlocksab4)();
    view = (int16_t)w16(st, 0);
    if (w16(st, S(0x124)) != 0) {
        for (si = 0; si < 8; si++) {
            if (w16(types, (uint16_t)(si * 2)) == 0) {
                view = si;
                break;
            }
        }
        W2C_CALL(w2c_newWorldViewBlocksab4)(view);
    }
    cx = (int16_t)w16(st, (uint16_t)(S(0x189) + view * 0x14));
    si = (int16_t)w16(st, (uint16_t)(S(0x18b) + view * 0x14));
    cx = cx > 4 ? cx : 4;
    si = si > 4 ? si : 4;
    cx = cx < 0x6b ? cx : 0x6b;
    si = si < 0x97 ? si : 0x97;
    p16(st, S(0x17d), (uint16_t)cx);
    p16(st, S(0x17f), (uint16_t)si);
    p16(st, S(0x177), (uint16_t)(cx - 4));
    p16(st, S(0x17b), (uint16_t)(cx + 4));
    p16(st, S(0x175), (uint16_t)(si - 4));
    p16(st, S(0x179), (uint16_t)(si + 4));
    for (x = 0; x < 0x70; x++) {
        for (si = 0; si < 0x9c; si++) {
            terrain[(uint16_t)(si * 0xe0 + x * 2 + 1)] &= 0xdf;
            flags[(uint16_t)(si * 0x70 + x)] &= 0xbf;
        }
    }
    W2C_CALL(w2c_newWorldFileStepBlocksab4)();
    for (si = 0; si < 8; si++) {
        p16(rolls, (uint16_t)(si * 2), (uint16_t)W2C_ROLL(r, 1, 8, 0));
        if (w16(st, S(0x116)) != 0 && w16(types, (uint16_t)(si * 2)) == 0)
            p16(rolls, (uint16_t)(si * 2), (uint16_t)(w16(rolls, (uint16_t)(si * 2)) + 0x190));
    }
    W2C_CALL(w2c_diplomacyInitBlocksab4)();
#undef S
}
