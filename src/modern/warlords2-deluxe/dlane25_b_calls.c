#include "dlane25_b_calls.h"

W2D_CALLEE_HOOK(void, w2d_l25_b_blit, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g))
W2D_CALLEE_HOOK(void, w2d_l25_b_hline, (int16_t a, int16_t b, int16_t c))
W2D_CALLEE_HOOK(void, w2d_l25_b_vline, (int16_t a, int16_t b, int16_t c))
W2D_CALLEE_HOOK(void, w2d_l25_b_setColor, (int16_t a))
W2D_CALLEE_HOOK(void, w2d_l25_b_initBox, (void))
W2D_CALLEE_HOOK(void, w2d_l25_b_eraseBox, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l25_b_drawBox, (int16_t a, int16_t b))
