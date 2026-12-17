#include "dlane19_d_calls.h"

W2D_CALLEE_HOOK(void, w2d_l19_d_sendEndPath, (int16_t a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l19_d_ccMove, (void))
W2D_CALLEE_HOOK(void, w2d_l19_d_notifyView, (void))
W2D_CALLEE_HOOK(void, w2d_l19_d_setCursor, (int16_t a))
W2D_CALLEE_HOOK(int16_t, w2d_l19_d_flightItems, (uint32_t a))
W2D_CALLEE_HOOK(void, w2d_l19_d_dropShadow, (int16_t a))
