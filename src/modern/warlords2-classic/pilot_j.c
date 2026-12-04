#include "pilot_j.h"
#include <string.h>

static int16_t wordAt(const uint8_t *block, uint16_t byteOffset) {
    return (int16_t)(uint16_t)(block[byteOffset] | (block[byteOffset + 1] << 8));
}

static void setWord(uint8_t *block, uint16_t byteOffset, int16_t value) {
    block[byteOffset] = (uint8_t)((uint16_t)value & 0xff);
    block[byteOffset + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* 1.02 4fef:0d4f (FUN_4fef_0d4f): bit i is set when the neighbour of (x, y) at the delta pair i (8 pairs of words at
   workspace +0xbc, x then y) is tile 4 or off the map (x 0..111, y 0..155). The tile is read before the bounds test,
   with 16-bit offset arithmetic, as in the original. */
uint16_t w2c_mapNeighbourBlockedMask(int16_t x, int16_t y, const uint8_t *workspace) {
    uint16_t mask = 0;
    for (int16_t i = 0; i < 8; i++) {
        int16_t nx = (int16_t)(x + wordAt(workspace, (uint16_t)(0xbc + i * 4)));
        int16_t ny = (int16_t)(y + wordAt(workspace, (uint16_t)(0xbe + i * 4)));
        uint8_t tile = workspace[(uint16_t)(ny * 0x70 + nx + 0x6120)];
        if (tile == 4 || ny > 0x9b || nx > 0x6f || ny < 0 || nx < 0) {
            mask = (uint16_t)(mask | (1u << i));
        }
    }
    return mask;
}

/* 1.02 4e47:001f (FUN_4e47_001f): counts the workspace tiles (112 x 156 at +0x6120) that are 5, 6 or 7, then stores
   count / 100 * (word at +0x3c) at +0x1f54 and zero at +0x1f52. */
void w2c_mapWorkspaceSetLandTarget(uint8_t *workspace) {
    int16_t count = 0;
    for (int16_t x = 0; x < 0x70; x++) {
        for (int16_t y = 0; y < 0x9c; y++) {
            uint8_t tile = workspace[(uint16_t)(y * 0x70 + x + 0x6120)];
            if (tile == 7 || tile == 5 || tile == 6) {
                count++;
            }
        }
    }
    setWord(workspace, 0x1f54, (int16_t)((count / 100) * wordAt(workspace, 0x3c)));
    setWord(workspace, 0x1f52, 0);
}

/* 1.02 4c49:0206 (FUN_4c49_0206): for i in 0..3, with j = (i+1)%4, compares (0x38-x)/(0x4e-y) of the point pair at
   workspace +0x254+4i against that of the pair at +0x244+4j; when the first is smaller the two 4-byte pairs swap. */
void w2c_mapWorkspaceOrderCornerPairs(uint8_t *workspace) {
    for (int16_t i = 0; i < 4; i++) {
        int16_t j = (int16_t)((i + 1) % 4);
        uint8_t *a = workspace + i * 4;
        uint8_t *b = workspace + j * 4;
        double left = (double)(int16_t)(0x38 - wordAt(a, 0x254)) / (double)(int16_t)(0x4e - wordAt(a, 0x256));
        double right = (double)(int16_t)(0x38 - wordAt(b, 0x244)) / (double)(int16_t)(0x4e - wordAt(b, 0x246));
        if (left < right) {
            uint8_t saved[4];
            memcpy(saved, a + 0x254, 4);
            memcpy(a + 0x254, b + 0x244, 4);
            memcpy(b + 0x244, saved, 4);
        }
    }
}

/* 1.02 59bf:0cc3 (FUN_59bf_0cc3): returns at once. */
void w2c_doNothingA(void) {
}

/* 1.02 59bf:0cc8 (FUN_59bf_0cc8): returns at once. */
void w2c_doNothingB(void) {
}
