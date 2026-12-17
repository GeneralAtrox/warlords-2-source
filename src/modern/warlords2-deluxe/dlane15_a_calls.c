#include "dlane15_a_calls.h"

W2D_CALLEE_HOOK(void, w2d_l15a_updateCity, (int16_t a))
W2D_CALLEE_HOOK(void, w2d_l15a_refreshPanel, (void))
W2D_CALLEE_HOOK(void, w2d_l15a_playerLeft, (void))
W2D_CALLEE_HOOK(void, w2d_l15a_deleteArmy, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l15a_redrawAt, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l15a_interruptChoice, (int16_t a))
W2D_CALLEE_HOOK(int16_t, w2d_l15a_openInterrupt, (void))
W2D_CALLEE_HOOK(void, w2d_l15a_redrawMap, (void))
