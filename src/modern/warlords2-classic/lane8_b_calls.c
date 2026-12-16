#include "lane8_b_calls.h"

W2C_CALLEE_HOOK(int16_t, w2c_l8bSackValue, (int16_t a))
W2C_CALLEE_HOOK(int16_t, w2c_l8bPillageValue, (int16_t a))
W2C_CALLEE_HOOK(int16_t, w2c_l8bCheckQuest, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e))
W2C_CALLEE_HOOK(void, w2c_l8bArmyTypeRecord, (int16_t a, uint8_t *b))
W2C_CALLEE_HOOK(void, w2c_l8bAllocViewBoxSave, (void))
