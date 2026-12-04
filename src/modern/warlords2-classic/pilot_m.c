#include "pilot_m.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

/* 1.02 5db9:04c0 (FUN_5db9_04c0): an empty function, push bp / mov bp,sp / pop bp / retf. */
void w2c_doNothingAt5db9(void) {}

/* 1.02 5f19:07f8 (FUN_5f19_07f8): 1 when any of the records in the far block (the far pointer at 451b:018e)
   is in use and has the key. Count word at +0x24a, records of 0x5c bytes from +0x24c; a record is in use when
   its word +0 is not zero, and holds its key in word +4. The count is walked downwards, 16 bits wide. */
int16_t w2c_activeRecordWithKeyExists(int16_t key, const uint8_t *block)
{
    uint16_t i = word16(block, 0x24a);
    while (i != 0) {
        --i;
        uint16_t at = (uint16_t)(i * 0x5c);
        if (word16(block, (uint16_t)(at + 0x24c)) != 0 && (int16_t)word16(block, (uint16_t)(at + 0x250)) == key)
            return 1;
    }
    return 0;
}

/* 1.02 4fef:0e47 (FUN_4fef_0e47): which of the eight neighbours of (x, y) are blocked, one bit each. The
   neighbour offsets are the eight (dx, dy) word pairs at +0xbc of the random-map workspace (the far pointer at
   451b:002a). A neighbour is blocked when it is off the 112 x 156 map or its tile byte (+0x6120 + y * 0x70 + x)
   is 5 or 6. */
uint16_t w2c_neighbourBlockedMask(int16_t x, int16_t y, const uint8_t *workspace)
{
    uint16_t mask = 0;
    for (int16_t i = 0; i < 8; ++i) {
        int16_t nx = (int16_t)(x + (int16_t)word16(workspace, (uint16_t)(i * 4 + 0xbc)));
        int16_t ny = (int16_t)(y + (int16_t)word16(workspace, (uint16_t)(i * 4 + 0xbe)));
        int blocked = nx < 0 || ny < 0 || nx >= 0x70 || ny >= 0x9c;
        uint8_t tile = workspace[(uint16_t)(ny * 0x70 + nx + 0x6120)];
        if (tile == 6 || tile == 5)
            blocked = 1;
        if (blocked)
            mask = (uint16_t)(mask | 1u << i);
    }
    return mask;
}
