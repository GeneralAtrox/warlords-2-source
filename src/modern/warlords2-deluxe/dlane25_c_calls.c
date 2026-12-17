#include "dlane25_c_calls.h"

W2D_CALLEE_HOOK(void, w2d_l25_c_blit, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g))
W2D_CALLEE_HOOK(void, w2d_l25_c_notifyView, (void))
W2D_CALLEE_HOOK(void, w2d_l25_c_setColor, (int16_t a))
W2D_CALLEE_HOOK(void, w2d_l25_c_fillRect, (int16_t a, int16_t b, int16_t c, int16_t d))
W2D_CALLEE_HOOK(void, w2d_l25_c_cursorAnim, (int16_t a, int16_t b, int16_t c, int16_t d))
W2D_CALLEE_HOOK(void, w2d_l25_c_drawArmy, (int16_t a, int16_t b, int16_t c))
W2D_CALLEE_HOOK(uint8_t, w2d_l25_c_inView, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l25_c_centre, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l25_c_redrawDisplay, (void))
W2D_CALLEE_HOOK(void, w2d_l25_c_refresh, (void))
W2D_CALLEE_HOOK(void, w2d_l25_c_centreView, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(int16_t, w2d_l25_c_unseen, (int16_t a, int16_t b, int16_t c))
