#include "dlane10_setup.h"

void w2d_sceninfCursor(void)
{
    W2D_CALL(w2d_l10_cursor)(1);
}

void w2d_sceninfPrePost(int16_t phase, const int16_t *dialog)
{
    if (phase == 2) W2D_CALL(w2d_l10_shadow)(*dialog);
}

void w2d_newscenCursor(void)
{
    W2D_CALL(w2d_l10_cursor)(1);
}

void w2d_newscenPrePost(int16_t phase)
{
    if (phase == 2) W2D_CALL(w2d_l10_shadow)(2);
    if (phase == 16) W2D_CALL(w2d_l10_notify)();
}

/* The DOS draw callback returns immediately. */
void w2d_newscenDraw(void)
{
}

void w2d_setupCursor(const uint8_t *busy)
{
    if (!*busy) W2D_CALL(w2d_l10_cursor)(1);
}

void w2d_setupPrePost(int16_t phase)
{
    if (phase == 1) W2D_CALL(w2d_l10_hide)(2);
    if (phase == 4) W2D_CALL(w2d_l10_show)(2);
}

/* The DOS draw callback returns immediately. */
void w2d_setupDraw(void)
{
}

void w2d_startupCursor(const uint8_t *busy)
{
    if (!*busy) W2D_CALL(w2d_l10_cursor)(1);
}

void w2d_startupPrePost(int16_t phase)
{
    if (phase == 1) W2D_CALL(w2d_l10_hide)(2);
    if (phase == 2) W2D_CALL(w2d_l10_quote)();
    if (phase == 4) W2D_CALL(w2d_l10_show)(2);
}
