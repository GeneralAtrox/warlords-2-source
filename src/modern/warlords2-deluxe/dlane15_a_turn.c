#include "dlane15_a.h"

/* 2.2.4 654d:05f5. Empty in the original (push bp; mov bp,sp; pop bp; retf); nothing calls it directly. */
void w2d_computerTurnIdleA(void)
{
}

/* 2.2.4 654d:0e4e. Empty in the original, like 654d:05f5. */
void w2d_computerTurnIdleB(void)
{
}

/* 2.2.4 654d:0e49. The computer turn's phase trace: 654d:0000 calls it with 0 and the phase's name ("Diplomacy",
   "move Hero", ... or the "Begin player %d" text it formats at ds:0x99ee). The shipped body is empty and ignores
   its arguments. */
void w2d_traceComputerPhase(void)
{
}

/* 2.2.4 654d:056a. keyboard is the BIOS shift-state byte 0000:0417. With Alt (bit 3) or either Shift (bits 0-1)
   held the interrupt dialog 89c3:0000 opens: its answer 4 calls 7c1f:0000 with 0, answer 5 tells the other
   players this one left (1762:2422) and ends the turn with 1. Every other case returns 0. */
uint8_t w2d_checkComputerTurnInterruptBlocks(const uint8_t *keyboard)
{
    if (!(keyboard[0] & 8) && !(keyboard[0] & 3))
        return 0;
    switch (W2D_CALL(w2d_l15a_openInterrupt)()) {
    case 4:
        W2D_CALL(w2d_l15a_interruptChoice)(0);
        return 0;
    case 5:
        W2D_CALL(w2d_l15a_playerLeft)();
        return 1;
    default:
        return 0;
    }
}

/* 2.2.4 654d:05b6. Sets the level word of every living side (3ba8:0x137) to 1 when computer is non-zero, else
   to 0, sides 7 down to 0. */
void w2d_setLivingSidesLevelBlocks(int16_t computer, uint8_t *state)
{
    for (uint32_t side = 8; side-- > 0;) {
        if (l15a_rd16(state, L15A_ALIVE + 2 * side))
            l15a_wr16(state, L15A_LEVELS + 2 * side, computer != 0);
    }
}

/* 2.2.4 654d:06bc. On first use points the far pointer ds:0x7d2e at the city route table ds:0x785e (six neighbour
   bytes per city, then their distances 600 bytes on) and sets the ready word ds:0xb1e. data_segment is the
   DGROUP segment the original stores from DS. */
void w2d_pointCityRoutesBlocks(uint16_t data_segment, uint8_t *ready, uint8_t *routes)
{
    if (l15a_rd16(ready, 0))
        return;
    l15a_wr16(routes, 2, (int16_t)data_segment);
    l15a_wr16(routes, 0, 0x785e);
    l15a_wr16(ready, 0, 1);
}

/* 2.2.4 654d:0a84. 1 when the side to move has level 1 or the computer-turn word ds:0xb20 is set (654d:0000 holds
   it for the whole computer turn), else 0. Its callers use it to skip what only a watching human needs. */
int16_t w2d_isComputerActingBlocks(const uint8_t *state, const uint8_t *acting)
{
    uint32_t side = (uint16_t)l15a_rd16(state, L15A_SIDE);
    return l15a_rd16(state, L15A_LEVELS + 2 * side) == 1 || l15a_rd16(acting, 0) != 0;
}
