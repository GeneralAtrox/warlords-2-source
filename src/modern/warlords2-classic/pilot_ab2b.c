#include "pilot_a.h"
#include "pilot_ab2.h"
#include "pilot_z.h"

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* Blesses one army at the temple: not again for the same temple (its bit in the army's flag word +0xc), +1 strength,
   a hero (type +4 is 0x1c) also +1 experience. Returns 1 when it was blessed. */
static int16_t blessArmy(uint8_t *army, uint16_t bit)
{
    if ((rd(army, 0xc) & bit) != 0)
        return 0;
    w2c_addArmyStrengthBlock(army, 1);
    wr(army, 0xc, (uint16_t)(rd(army, 0xc) | bit));
    return 1;
}

/* 1.02 6536:08a1 (temple_bless): blesses the armies of the group (the leader behind ds:0x5e62, or the eight far
   pointers at ds:0x5e3e when the word at ds:0x2bda is set; only the first group member when it is clear) at temple
   site `temple`. The first four temples (site type +0x18 == 1) own the flag bits 2, 4, 8 and 0x10; each army gets
   its temple's bit once, +1 strength (addArmyStrength) and, for a hero, +1 experience (7563:04f1, original). The
   message "n armies are blessed" is built into the buffer at ds:0x5c38 (get_string 0x37/0x38 then sprintf, originals)
   and shown (8065:1160) when it is not a computer turn. */
void w2c_blessArmiesAtTempleBlock(int16_t temple, const uint8_t *twoMarked, const uint8_t *siteCount,
                                  const uint8_t *sites, uint8_t *leader, uint8_t *a0, uint8_t *a1, uint8_t *a2,
                                  uint8_t *a3, uint8_t *a4, uint8_t *a5, uint8_t *a6, uint8_t *a7,
                                  uint8_t *message, const uint8_t *side, const uint8_t *sideTypes,
                                  const uint8_t *humanOverride)
{
    int16_t first[4] = {-1, -1, -1, -1}, i, blessed = 0, n;
    uint8_t *list[8];
    uint32_t text;
    list[0] = a0; list[1] = a1; list[2] = a2; list[3] = a3; list[4] = a4; list[5] = a5; list[6] = a6; list[7] = a7;
    for (i = 0; i < (int16_t)rd(siteCount, 0); i++) {
        if (sites[(uint16_t)(i * 0x1f + 0x18)] != 1)
            continue;
        for (n = 0; n < 4; n++) {
            if (first[n] < 0) {
                first[n] = i;
                break;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        uint8_t *army = rd(twoMarked, 0) != 0 ? list[i] : leader;
        if (army != NULL) {
            for (n = 0; n < 4; n++) {
                if (temple == first[n]) {
                    if (blessArmy(army, (uint16_t)(2 << n))) {
                        blessed++;
                        if (army[4] == 0x1c)
                            W2C_CALL(w2c_addHeroExperienceBlocksab2)(army, 1);
                    }
                    break;
                }
            }
            if (rd(twoMarked, 0) == 0)
                break;
        } else if (rd(twoMarked, 0) == 0) {
            continue;
        }
    }
    if (blessed == 0) {
        text = W2C_CALL(w2c_getStringBlocksab2)(0x37, 0);
        W2C_CALL(w2c_sprintfPlainBlocksab2)(message, text);
    } else if (blessed == 1) {
        text = W2C_CALL(w2c_getStringBlocksab2)(0x38, 0);
        W2C_CALL(w2c_sprintfPlainBlocksab2)(message, text);
    } else {
        text = W2C_CALL(w2c_getStringBlocksab2)(0x38, 1);
        W2C_CALL(w2c_sprintfCountBlocksab2)(message, text, blessed);
    }
    if (w2c_isComputerTurn(side, sideTypes, humanOverride) == 0)
        W2C_CALL(w2c_showMessageTitleBlocksab2)(message, W2C_CALL(w2c_getStringBlocksab2)(0x38, 2));
}
