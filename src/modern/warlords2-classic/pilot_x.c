#include "pilot_x.h"

/* 1.02 8065:225b (FUN_8065_225b): the turn counter (word 3c04:0x135), but at least 1. */
int16_t w2c_gameTurnBlock(const uint8_t *turn)
{
    int16_t value = (int16_t)(turn[0] | turn[1] << 8);
    return value > 1 ? value : 1;
}
