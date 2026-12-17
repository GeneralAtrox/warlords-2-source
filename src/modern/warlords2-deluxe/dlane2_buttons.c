#include "dlane2.h"
#include <string.h>

/* SAGE stores a far pointer to the first packed button in DGROUP. */
static void selectButtons(uint8_t *table)
{
    uint32_t address = 0x3e970016UL;
    memcpy(table, &address, 4);
}

static int16_t buttonWord(const uint8_t *p)
{
    int16_t v;
    memcpy(&v, p, 2);
    return v;
}

void w2d_moveButton(int16_t id, int16_t x, int16_t y, int16_t redraw, uint8_t *table, uint8_t *view, uint8_t *dirty)
{
    int16_t index;
    uint8_t *button;
    selectButtons(table);
    index = W2D_CALL(w2d_l2_buttonIndex)(id);
    if (index < 0)
        return;
    if (redraw)
        W2D_CALL(w2d_l2_eraseButton)(id);
    button = view + 22 + 33 * index;
    memcpy(button + 2, &x, 2);
    memcpy(button + 4, &y, 2);
    button[19] = 1;
    *dirty = 1;
    if (redraw)
        W2D_CALL(w2d_l2_drawButton)(index);
}

void w2d_changeButtonState(int16_t id, int16_t state, uint8_t *table, uint8_t *view)
{
    int16_t index, old;
    uint8_t *button;
    selectButtons(table);
    index = W2D_CALL(w2d_l2_buttonIndex)(id);
    if (index < 0)
        return;
    button = view + 22 + 33 * index;
    old = buttonWord(button + 14);
    if (old == state || old == 2 || old == 10 || old == -1)
        return;
    memcpy(button + 14, &state, 2);
    if (state != -1)
        W2D_CALL(w2d_l2_drawButton)(index);
}

void w2d_xSetButton(int16_t id, int16_t state, uint8_t *table, uint8_t *view, uint8_t *dirty)
{
    int16_t index;
    uint8_t *button;
    selectButtons(table);
    index = W2D_CALL(w2d_l2_buttonIndex)(id);
    if (index < 0)
        return;
    button = view + 22 + 33 * index;
    if (buttonWord(button + 14) != state) {
        memcpy(button + 14, &state, 2);
        button[19] = 1;
        *dirty = 1;
    }
}

void w2d_xDisableButton(int16_t id, uint8_t *table, uint8_t *view)
{
    int16_t index;
    selectButtons(table);
    index = W2D_CALL(w2d_l2_buttonIndex)(id);
    if (index >= 0 && buttonWord(view + 36 + 33 * index) != -1)
        W2D_CALL(w2d_l2_eraseButton)(id);
}

void w2d_xMarkButton(int16_t id, uint8_t *table, uint8_t *view, uint8_t *dirty)
{
    int16_t index;
    selectButtons(table);
    index = W2D_CALL(w2d_l2_buttonIndex)(id);
    if (index >= 0) {
        view[41 + 33 * index] = 1;
        *dirty = 1;
    }
}

void w2d_markAllButtons(uint8_t *table, uint8_t *view, uint8_t *dirty)
{
    int16_t i;
    selectButtons(table);
    for (i = 0; i < buttonWord(view + 2); ++i)
        view[41 + 33 * i] = 1;
    *dirty = 1;
}
