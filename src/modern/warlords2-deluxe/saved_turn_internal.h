#ifndef WARLORDS2_DELUXE_SAVED_TURN_INTERNAL_H
#define WARLORDS2_DELUXE_SAVED_TURN_INTERNAL_H
#include "saved_player.h"

static inline void put_word(uint8_t *p, int val)
{
    p[0] = (uint8_t)val;
    p[1] = (uint8_t)((uint16_t)val >> 8);
}

void w2d_prepareSideMap(W2DSavedCitySession *s, int side);
void w2d_prepareHumanTurn(W2DSavedCitySession *s);

#endif
