#ifndef WARLORDS2_CLASSIC_RANDOM_H
#define WARLORDS2_CLASSIC_RANDOM_H
#include <stdint.h>
typedef struct {
    uint32_t state;
} W2cRandom;
void w2c_srand(W2cRandom *r, uint16_t seed);
int16_t w2c_rand(W2cRandom *r);
int16_t w2c_dice(W2cRandom *r, int16_t count, int16_t faces, int16_t adjustment);
#endif
