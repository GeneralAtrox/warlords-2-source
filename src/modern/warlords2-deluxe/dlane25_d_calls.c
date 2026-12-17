#include "dlane25_d_calls.h"

W2D_CALLEE_HOOK(void, w2d_l25_d_print, (uint32_t a))
W2D_CALLEE_HOOK(void, w2d_l25_d_transScreen, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g))
W2D_CALLEE_HOOK(void, w2d_l25_d_trans, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g, int16_t h))
W2D_CALLEE_HOOK(void, w2d_l25_d_clearEvents, (void))
W2D_CALLEE_HOOK(void, w2d_l25_d_shield, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e))
W2D_CALLEE_HOOK(void, w2d_l25_d_loadView, (void))
W2D_CALLEE_HOOK(void, w2d_l25_d_storeView, (void))
