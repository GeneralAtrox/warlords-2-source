#include "dlane14_b_calls.h"

W2D_CALLEE_HOOK(void, w2d_l14_bLine, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e))
W2D_CALLEE_HOOK(void, w2d_l14_bSetColor, (int16_t a))
W2D_CALLEE_HOOK(void, w2d_l14_bFillRect, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e))
W2D_CALLEE_HOOK(void, w2d_l14_bStartCursorAnim, (int16_t a, int16_t b, int16_t c, int16_t d))
W2D_CALLEE_HOOK(void, w2d_l14_bStopCursorAnim, (void))
W2D_CALLEE_HOOK(void, w2d_l14_bBlinkCursorArmy, (void))
W2D_CALLEE_HOOK(uint8_t, w2d_l14_bSeenArea, (int16_t a, int16_t b, int16_t c, int16_t d))
