#ifndef WARLORDS2_CLASSIC_PILOT_M_H
#define WARLORDS2_CLASSIC_PILOT_M_H
#include <stdint.h>

/* Globals are passed as pointers to blocks with the original byte layout. */
void w2c_doNothingAt5db9(void);
int16_t w2c_activeRecordWithKeyExists(int16_t key, const uint8_t *block);
uint16_t w2c_neighbourBlockedMask(int16_t x, int16_t y, const uint8_t *workspace);
#endif
