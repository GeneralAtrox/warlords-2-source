#include "dlane14_a_calls.h"

W2D_CALLEE_HOOK(void, w2d_l14_aAddArmy, (const uint8_t *a, int16_t b))
W2D_CALLEE_HOOK(void, w2d_l14_aDeleteArmy, (const uint8_t *a))
W2D_CALLEE_HOOK(void, w2d_l14_aNotifyView, (void))
W2D_CALLEE_HOOK(void, w2d_l14_aRebuildOccupancy, (void))
W2D_CALLEE_HOOK(void, w2d_l14_aRefreshCities, (void))
W2D_CALLEE_HOOK(void, w2d_l14_aClearRoute, (void))
W2D_CALLEE_HOOK(void, w2d_l14_aDropHeroItems, (const uint8_t *a, int16_t b, int16_t c))
W2D_CALLEE_HOOK(void, w2d_l14_aRefreshPanel, (void))
W2D_CALLEE_HOOK(void, w2d_l14_aRedrawMap, (void))
W2D_CALLEE_HOOK(uint8_t, w2d_l14_aConfirm, (const uint8_t *a, const uint8_t *b, const uint8_t *c, const uint8_t *d, const uint8_t *e))
