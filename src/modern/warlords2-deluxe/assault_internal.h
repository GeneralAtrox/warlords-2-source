#ifndef WARLORDS2_DELUXE_ASSAULT_INTERNAL_H
#define WARLORDS2_DELUXE_ASSAULT_INTERNAL_H
#include "assault.h"

static inline int16_t read_word(const uint8_t *bytes)
{
    uint16_t bits = (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
    return bits < 32768u ? (int16_t)bits : (int16_t)((int32_t)bits - 65536);
}

static inline void write_word(uint8_t *bytes, int16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)((uint16_t)value >> 8);
}

#endif
