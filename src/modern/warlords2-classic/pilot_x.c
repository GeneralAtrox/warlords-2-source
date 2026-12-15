#include "pilot_x.h"
#include "image_bridge.h"

/* 1.02 8065:225b (FUN_8065_225b): the turn counter (word 3c04:0x135), but at least 1. */
int16_t w2c_gameTurnBlock(const uint8_t *turn)
{
    W2cBridge *b = w2c_bridgeReset();
    b->turn.round = (uint16_t)w2c_bridgeWord(turn, 0);
    return w2c_gameTurn(&b->turn);
}
