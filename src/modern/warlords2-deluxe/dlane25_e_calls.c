#include "dlane25_e_calls.h"

W2D_CALLEE_HOOK(void, w2d_l25_e_exposeMap, (int16_t a, int16_t b, int16_t c, int16_t d))
W2D_CALLEE_HOOK(void, w2d_l25_e_mapPage, (int16_t a))
W2D_CALLEE_HOOK(uint32_t, w2d_l25_e_text, (int16_t a, int16_t b, int16_t c))
W2D_CALLEE_HOOK(void, w2d_l25_e_message, (uint32_t a, int16_t b, int16_t c))
W2D_CALLEE_HOOK(uint8_t, w2d_l25_e_hiddenMask, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l25_e_exposeRect, (int16_t a, int16_t b, int16_t c, int16_t d))
W2D_CALLEE_HOOK(void, w2d_l25_e_clearFog, (void))
