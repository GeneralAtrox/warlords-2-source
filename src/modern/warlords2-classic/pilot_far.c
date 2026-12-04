#include "pilot_far.h"

static int16_t wordAt(const uint8_t *block, uint16_t byteOffset) {
    return (int16_t)(uint16_t)(block[byteOffset] | (block[byteOffset + 1] << 8));
}

/* 1.02 4e47:0099 (FUN_4e47_0099): 1 when the random-map workspace word at +0x1f54 is not above the word at
   +0x1f52 (signed). The workspace is the block the far pointer at 451b:002a points at. */
int16_t w2c_mapWorkspaceCountReached(const uint8_t *workspace) {
    return wordAt(workspace, 0x1f54) <= wordAt(workspace, 0x1f52) ? 1 : 0;
}

/* 1.02 5311:0a7f (FUN_5311_0a7f): 1 when the workspace tile byte at +0x6120 + y*0x70 + x is 7, 4 or 5.
   workspace is the far pointer at 451b:002a itself; the offset is 16-bit arithmetic as in the original. */
int16_t w2c_mapWorkspaceTileIs457(int16_t x, int16_t y, const uint8_t *const *workspace) {
    uint8_t tile = (*workspace)[(uint16_t)(y * 0x70 + x + 0x6120)];
    return tile == 7 || tile == 4 || tile == 5 ? 1 : 0;
}
