#include "pilot_z.h"
#include "pilot_z5.h"
#include "pilot_zw.h"

/* Original callees. 59bf:0d7b: sets the AI block's skill values for a mode (0 easy, 1 medium, 2 other) and
   player. 57ea:0e4b: moves the army along its path (second argument -1). 5ad0:0c5b (ai_send_army_home): orders
   the army back to a city. */
W2C_CALLEE_HOOK(void, w2c_setComputerSkillBlocks, (int16_t mode, int16_t player))
W2C_CALLEE_HOOK(void, w2c_moveArmyAlongPathBlocks, (int16_t army, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_sendArmyHomeBlocks, (int16_t army))

/* 1.02 59bf:084d (ai_data_init): clears the AI block's counters (words +0, 0xc, 0x16..0x1e, 0x22..0x24,
   0x26..0x36, 0x4a, 0x4c; +0x20 becomes 10), gives every city the status byte (4 when the word at 3c04:0x128
   is set, else 0), clears its +0xba byte and sets its +0x11e byte to 1 or 0 by the word at 3c04:0x124, runs
   0d7b with mode 0 or 1 (by the table word 0xc0+2*player) when the table word 0xd0+2*player is set, else 2,
   then clears the four plan records' first words and seven arrays of eight words. */
void w2c_initComputerPlayerBlock(int16_t player, uint8_t *ai, const uint8_t *cities, const uint8_t *flags,
                                 const uint8_t *modes)
{
    uint16_t n, i;
    int16_t mode = 2;
    static const uint16_t zeroed[] = {0x4a, 0, 0xc, 0x16, 0x18, 0x1a, 0x1c, 0x1e, 0x22, 0x24, 0x4c, 0x26,
                                      0x28, 0x2a, 0x2c, 0x2e, 0x30, 0x32, 0x34, 0x36};
    static const uint16_t arrays[] = {0x41c, 0x40c, 0x3fc, 0x3ec, 0x3dc, 0x3cc, 0x3bc};
    for (i = 0; i < sizeof(zeroed) / sizeof(zeroed[0]); i++)
        zPut(ai, zeroed[i], 0);
    zPut(ai, 0x20, 10);
    n = zWord(cities, 0);
    while (n != 0) {
        n--;
        ai[(uint16_t)(0x56 + n)] = zWord(flags, 4) != 0 ? 4 : 0;
        ai[(uint16_t)(0xba + n)] = 0;
        ai[(uint16_t)(0x11e + n)] = 0;
        if (zWord(flags, 0) != 0)
            ai[(uint16_t)(0x11e + n)] |= 1;
    }
    if (zWord(modes, (uint16_t)(0x10 + player * 2)) != 0) {
        uint16_t kind = zWord(modes, (uint16_t)(player * 2));
        if (kind == 0)
            mode = 0;
        else if (kind == 1)
            mode = 1;
    }
    W2C_CALL(w2c_setComputerSkillBlocks)(mode, player);
    for (i = 4; i != 0;)
        zPut(ai, (uint16_t)(--i * 0x5c + 0x24c), 0);
    for (i = 8; i != 0;) {
        unsigned k;
        i--;
        for (k = 0; k < sizeof(arrays) / sizeof(arrays[0]); k++)
            zPut(ai, (uint16_t)(i * 2 + arrays[k]), 0);
    }
}

/* 1.02 5ad0:0284 (ai_phase_move_search): notes whether a city of the side has AI status 7, clears the scout
   counters ai+0x22 / ai+0x24, then makes two passes over the armies, last first (pass 0 heroes of type 0x1c,
   pass 1 the rest): an army of the side that is placed and has flag 0x20 either loses its order bits (a hero when
   a status-7 city exists, or a type whose table flag is set when ai+0x24 > 7 and strength < 4) or is moved
   along its path (0e4b, -1) and counted in ai+0x22, or ai+0x24 for table-flagged types. */
void w2c_resumeComputerScoutsBlock(uint8_t *ai, const uint8_t *cities, const uint8_t *side,
                                   const uint8_t *armyCount, uint8_t *armies, const uint8_t *types)
{
    int16_t found = 0, pass;
    uint16_t n = zWord(cities, 0);
    while (n != 0) {
        n--;
        if ((int8_t)cities[(uint16_t)(2 + n * 0x41 + 0x15)] == zSWord(side, 0) && ai[(uint16_t)(0x56 + n)] == 7)
            found = 1;
    }
    zPut(ai, 0x22, 0);
    zPut(ai, 0x24, 0);
    for (pass = 0; pass < 2; pass++) {
        n = zWord(armyCount, 0);
        while (n != 0) {
            uint8_t *a = armies + (uint16_t)(--n * 0x16);
            uint8_t type = a[4];
            if (a[5] != side[0] || zSWord(a, 0) == -1 || !(zWord(a, 0xc) & 0x20))
                continue;
            if ((type == 0x1c && pass != 0) || (type != 0x1c && pass == 0))
                continue;
            if ((type == 0x1c && found) ||
                (types[(int16_t)((int8_t)type * 6)] != 0 && zSWord(ai, 0x24) > 7 && (int8_t)a[8] < 4)) {
                a[0xe] &= 0xf0;
                a[0xf] &= 1;
                zPut(a, 0xc, (int16_t)(zWord(a, 0xc) & 0xffdf));
                continue;
            }
            W2C_CALL(w2c_moveArmyAlongPathBlocks)((int16_t)n, -1);
            if ((int8_t)a[5] == zSWord(side, 0)) {
                if (types[(int16_t)((int8_t)a[4] * 6)] == 0)
                    zPut(ai, 0x22, (int16_t)(zSWord(ai, 0x22) + 1));
                else
                    zPut(ai, 0x24, (int16_t)(zSWord(ai, 0x24) + 1));
            }
        }
    }
}

/* The terrain class byte under (x, y): tile byte at y*0xe0 + x*2 of the map block, looked up in the class table. */
static uint8_t terrainClass(const uint8_t *map, const uint8_t *cls, int16_t x, int16_t y)
{
    return cls[map[(uint16_t)((uint16_t)(y * 0xe0) + (uint16_t)(x * 2))]];
}

/* 1.02 5ad0:0888 (ai_phase_rescue): for each army of the side, last first, that is placed and whose byte +7 is at
   least byte +6: when +7 is exactly +6 plus 2, it is not on class 10 terrain, its order nibble (+0xe) is 1 and the
   city it targets (byte +0xf >> 1) is not on class 10 either, every army of the side on the same tile with order
   nibble 1 for the same city has its order bits cleared (+0xe & 0x80 bits only: and 0xf0 then 0x8f). Then an army
   without flag 0x20, order nibble 0 and not on class 10 terrain is sent home (0c5b). */
void w2c_rescueStrandedArmiesBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                   const uint8_t *map, const uint8_t *cls, const uint8_t *cities)
{
    uint16_t n = zWord(armyCount, 0);
    while (n != 0) {
        uint8_t *a = armies + (uint16_t)(--n * 0x16);
        if (a[5] != side[0] || zSWord(a, 0) == -1 || (int8_t)a[7] < (int8_t)a[6])
            continue;
        if ((int8_t)a[7] == (int16_t)((int8_t)a[6] + 2) &&
            terrainClass(map, cls, zSWord(a, 0), zSWord(a, 2)) != 0xa && (a[0xe] & 0xf) == 1) {
            uint16_t target = (uint16_t)((a[0xf] >> 1) & 0x7f);
            const uint8_t *city = cities + 2 + (uint16_t)(target * 0x41);
            if (terrainClass(map, cls, zSWord(city, 0), zSWord(city, 2)) != 0xa) {
                uint16_t m = zWord(armyCount, 0);
                while (m != 0) {
                    uint8_t *b = armies + (uint16_t)(--m * 0x16);
                    if (b[5] == side[0] && zSWord(b, 0) == zSWord(a, 0) && zSWord(b, 2) == zSWord(a, 2) &&
                        (b[0xe] & 0xf) == 1 && (uint16_t)((b[0xf] >> 1) & 0x7f) == target) {
                        b[0xe] &= 0xf0;
                        b[0xe] &= 0x8f;
                    }
                }
            }
        }
        if (!(zWord(a, 0xc) & 0x20) && (a[0xe] & 0xf) == 0 &&
            terrainClass(map, cls, zSWord(a, 0), zSWord(a, 2)) != 0xa)
            W2C_CALL(w2c_sendArmyHomeBlocks)((int16_t)n);
    }
}

/* 1.02 5ad0:0b4d (ai_phase_last_rescue): every placed army of the side, last first, whose byte +7 is exactly
   byte +6 plus 2 and that is not on class 10 terrain loses flag bits 0x80 and 0x20 outside 0xff5f of +0xc and its
   order nibble, gets destination words +0x12 and +0x14 of -1, and is sent home (0c5b). */
void w2c_reviewStrandedArmiesBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                   const uint8_t *map, const uint8_t *cls)
{
    uint16_t n = zWord(armyCount, 0);
    while (n != 0) {
        uint8_t *a = armies + (uint16_t)(--n * 0x16);
        if ((int8_t)a[5] != zSWord(side, 0) || zSWord(a, 0) == -1)
            continue;
        if ((int8_t)a[7] != (int16_t)((int8_t)a[6] + 2) || terrainClass(map, cls, zSWord(a, 0), zSWord(a, 2)) == 0xa)
            continue;
        zPut(a, 0xc, (int16_t)(zWord(a, 0xc) & 0xff5f));
        a[0xe] &= 0xf0;
        zPut(a, 0x14, -1);
        zPut(a, 0x12, -1);
        W2C_CALL(w2c_sendArmyHomeBlocks)((int16_t)n);
    }
}
