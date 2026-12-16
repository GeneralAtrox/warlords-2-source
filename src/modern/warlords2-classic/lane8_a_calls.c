#include "lane8_a_calls.h"

W2C_CALLEE_HOOK(void, w2c_l8aDrawSignpostDialog, (int16_t linesOnly))
W2C_CALLEE_HOOK(void, w2c_l8aSetSignpostLooks, (void))
W2C_CALLEE_HOOK(void, w2c_l8aSetRect, (uint64_t *rect, int16_t x, int16_t y, int16_t width, int16_t height))
W2C_CALLEE_HOOK(void, w2c_l8aMessageBoxLine3, (uint32_t title, uint32_t first, uint32_t second,
    const uint8_t *third, uint32_t fourth, uint32_t yes, uint32_t no))
W2C_CALLEE_HOOK(void, w2c_l8aMessageBoxLine4, (uint32_t title, uint32_t first, uint32_t second, uint32_t third,
    const uint8_t *fourth, uint32_t yes, uint32_t no))
W2C_CALLEE_HOOK(void, w2c_l8aConvertToRuins, (int16_t x, int16_t y, int16_t unused))
W2C_CALLEE_HOOK(int16_t, w2c_l8aMakeCityRuins, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_l8aNearMidnight, (void))
W2C_CALLEE_HOOK(int16_t, w2c_l8aBiosTimeOfDay, (int16_t command, uint8_t *ticks))
W2C_CALLEE_HOOK(void, w2c_l8aJoinTileGroups, (void))
