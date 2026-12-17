#include "dlane12_a.h"

/* Original DOS 2.2.4 callees for the lane 12 group a adapters: doScan (98d6:048c), the computer-player test
   (654d:0a84), and the resource file open, line read and close (1605:07e9, 1f05:0327, 1f05:0300). */
W2D_CALLEE_HOOK(int16_t, w2d_l12_aDoScan, (uint8_t *move, int16_t pass))
W2D_CALLEE_HOOK(int16_t, w2d_l12_aComputer, (void))
W2D_CALLEE_HOOK(int16_t, w2d_l12_aOpen, (int16_t kind, uint8_t *name, uint16_t mode))
W2D_CALLEE_HOOK(int16_t, w2d_l12_aReadLine, (int16_t handle, char *line, int16_t size))
W2D_CALLEE_HOOK(void, w2d_l12_aClose, (int16_t handle))
