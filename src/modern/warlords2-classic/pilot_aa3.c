#include "pilot_aa3.h"
#include "image_bridge_g1.h"
#include "startup.h"
#include <string.h>

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

/* 1.02 484e:0cc7 (diplomacy_flag_pending): for the current side (3c04:0x110) clears bits 4 and 5 of its diagonal
   entry in the 8x8 diplomacy matrix (3c04:0x153b), then looks at what each other side thinks of it: entry
   [other*8 + side] holds the current stance in bits 0-1 and the proposed one in bits 2-3. Any difference sets
   bit 4; bit 5 too when every difference is a proposal lower than the current stance. */
void w2c_flagPendingDiplomacyBlock(const uint8_t *side, uint8_t *diplomacy)
{
    int16_t self = (int16_t)word16(side, 0);
    int lower = 0, higher = 0;
    diplomacy[self * 9] &= 0xcf;
    for (int16_t other = 0; other < 8; ++other) {
        if (other == self)
            continue;
        uint8_t entry = diplomacy[other * 8 + self];
        int current = entry & 3, proposed = (entry & 0xc) >> 2;
        if (current != proposed) {
            if (proposed < current)
                lower = 1;
            else
                higher = 1;
        }
    }
    if (lower || higher)
        diplomacy[self * 9] |= 0x10;
    if (lower && !higher)
        diplomacy[self * 9] |= 0x20;
}

/* 1.02 484e:11bd (diplomacy_init): every one of the 64 entries loses bits 0-5; with the diplomacy option off
   (word 3c04:0x11c zero) its current and proposed stance are both set to 2. */
void w2c_diplomacyInitBlock(const uint8_t *enabled, uint8_t *diplomacy)
{
    W2cBridge *b = w2c_bridgeReset();
    memcpy(b->diplomacy, diplomacy, 64);
    w2c_diplomacyInit(&b->turn, w2c_bridgeWord(enabled, 0) != 0);
    memcpy(diplomacy, b->diplomacy, 64);
}

/* 1.02 558d:0a6e (FUN_558d_0a6e): 1 when the diplomacy option is on, the AI block (far pointer ds:0x40ee) has its
   word at +0x38 set, the current side is a computer (levels word at 3c04:0xd0 is nonzero), and some side present
   (words at 3c04:0x137) that is a human (levels word zero) with a policy word (ds:0x40f2) holds stance 2 toward
   `opponent` in the matrix entry [opponent*8 + side]. */
int16_t w2c_avoidHumanConflictBlock(int16_t opponent, const uint8_t *enabled, const uint8_t *ai,
                                    const uint8_t *levels, const uint8_t *side, const uint8_t *active,
                                    const uint8_t *diplomacy, const uint8_t *policy)
{
    int16_t result = 0;
    if (word16(enabled, 0) == 0 || word16(ai, 0x38) == 0 || word16(levels, (uint16_t)(word16(side, 0) * 2)) == 0)
        return 0;
    for (int16_t i = 7; i >= 0; --i)
        if (word16(active, (uint16_t)(i * 2)) != 0 && word16(levels, (uint16_t)(i * 2)) == 0 &&
            (diplomacy[opponent * 8 + i] & 3) == 2 && word16(policy, (uint16_t)(i * 2)) != 0)
            result = 1;
    return result;
}
