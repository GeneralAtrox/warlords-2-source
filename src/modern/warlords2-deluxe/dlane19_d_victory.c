#include "dlane19_d.h"

/* Handlers of the conquest dialog (0x0a) that 2.2.4 9c78:0000 opens when a city is taken. */

enum { DIALOG = 0x0a, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

/* 2.2.4 9c78:085a. */
void w2d_victoryCursor(void)
{
    W2D_CALL(w2d_l19_d_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 9c78:0867: the shadow once opened, a view notice on phase 16 (a 16-entry jump table at 9c78:0893). */
void w2d_victoryPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l19_d_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l19_d_notifyView)();
}

/* 2.2.4 9c78:08b3: the draw handler is empty. */
void w2d_victoryDraw(void)
{
}
