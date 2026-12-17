#include "dlane12_d.h"

/* 91a2:33ca: draws one map square at (x, y); the third word is 0 from w2d_installNewArmy's caller. */
W2D_CALLEE_HOOK(void, w2d_l12_dDrawSquare, (int16_t x, int16_t y, int16_t flag))
