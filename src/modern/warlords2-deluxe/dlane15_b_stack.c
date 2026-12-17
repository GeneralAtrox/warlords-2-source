#include "dlane15_b.h"

/* 2.2.4 6e89:05e0: the selected computer stack fights the stack at (x, y), result 3 of orderSelectedArmy. In a
   remote game (word 3ba8:0x159) whose check 91a2:31d4 answers yes the link is synchronised first (bb3d:0838). The
   battle is 8360:1473. Unless the game is quitting (byte ds:0xa8), the surviving group members (non-null far
   pointers at ds:0x8028) are counted and, when there are any, sent on to the selected army's destination (+0x12,
   +0x14, 1762:1291). Returns that count, 0 when quitting. */
int16_t w2d_fightStackAtSquareBlocks(int16_t x, int16_t y, const uint8_t *state, const uint8_t *quit,
                                     const uint8_t *group, const uint8_t *selected)
{
    int16_t survivors = 0;
    int remote = l15b_rd16(state, L15B_REMOTE) && W2D_CALL(w2d_l15b_remoteSquare)(x, y);
    if (remote)
        W2D_CALL(w2d_l15b_syncRemote)();
    W2D_CALL(w2d_l15b_fightStack)(x, y, 1);
    if (*quit)
        return 0;
    for (int16_t i = 7; i >= 0; --i) {
        if (l15b_rd16(group, (uint16_t)(i * 4)) || l15b_rd16(group, (uint16_t)(i * 4 + 2)))
            ++survivors;
    }
    if (survivors)
        W2D_CALL(w2d_l15b_moveStackTo)(l15b_rd16(selected, 0x12), l15b_rd16(selected, 0x14));
    return survivors;
}

/* 2.2.4 6e89:1191 (no caller in 2.2.4): fills out[d] for the nine directions d (0 north, clockwise, 8 the square
   itself) around (x, y): 0xff off the map, 0 where an army stands (low five bits of the occupancy byte), else the
   terrain class (3ba8:0x710) of the square's tile, sign-extended. Returns 1. */
int16_t w2d_surveyNeighbourSquaresBlocks(int16_t x, int16_t y, uint8_t *out, const uint8_t *state,
                                         const uint8_t *tiles, const uint8_t *occupancy, const uint8_t *steps)
{
    for (int16_t d = 8; d >= 0; --d) {
        uint16_t at = (uint16_t)(d * 2);
        int16_t sx = (int16_t)(x + l15b_rd16(steps, (uint16_t)(0x12 + at)));
        int16_t sy = (int16_t)(y + l15b_rd16(steps, at));
        l15b_wr16(out, at, 0xff);
        if (sx < 0 || sx >= 0x70 || sy < 0 || sy >= 0x9c)
            continue;
        if (occupancy[(uint16_t)((uint16_t)(sy * 0x70) + (uint16_t)sx)] & 0x1f) {
            l15b_wr16(out, at, 0);
            continue;
        }
        l15b_wr16(out, at, (int8_t)state[(uint16_t)(L15B_CLASSES +
                                                     tiles[(uint16_t)((uint16_t)(sy * 0xe0) + (uint16_t)(sx * 2))])]);
    }
    return 1;
}
