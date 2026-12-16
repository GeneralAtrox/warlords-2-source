#include "triumphs_dialog.h"
#include "lane4_calls.h"
#include <string.h>

enum { LOSSES = 0x1163, OWN_TEXTS = 0x51, OTHER_TEXTS = 0x56 };

void w2c_openTriumphsDialog(uint8_t *shown, const uint8_t *side, uint8_t *menu_locked)
{
    l4_put(shown, 0, l4_word(side, 0));
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawTriumphs)(1);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(0x14);
    W2C_CALL(w2c_l4TriumphLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

static void draw_pictures(int16_t shown)
{
    /* neutral-looking samples of the five kinds that are counted */
    static const int16_t army[5] = {4, 0x19, 0x1c, 5, 0x1d};
    for (int16_t side = 0; side < 8; ++side) {
        W2C_CALL(w2c_l4Part)(4, 0x190, side == shown ? 40 : 0, 48, 40, 0x80 + 48 * side, 0x6d);
        W2C_CALL(w2c_l4Sprite)(0x26, 32 * side, 0, 32, 36, 0x88 + 48 * side, 0x6f);
    }
    for (int16_t i = 0; i < 5; ++i)
        W2C_CALL(w2c_l4ArmySprite)(army[i], shown, L4_SCREEN, 0x68, 0xa8 + 35 * i, 0, 0, 0, 0, 1, 0, 0);
}

void w2c_drawTriumphsDialog(int16_t whole, uint8_t *menu_locked, const uint8_t *shown, const uint8_t *scenario,
    uint8_t *work)
{
    int own = l4_word(scenario, SCN_SIDE);
    int16_t other = l4_word(shown, 0);
    const uint8_t *losses = scenario + LOSSES + 80 * own + 10 * other;
    W2C_CALL(w2c_l4MouseHide)();
    if (whole && l4_word(menu_locked, 0)) W2C_CALL(w2c_l4RestoreArea)(0x40, 0x75, 0x170, 0xa8);
    else if (whole) {
        l4_put(menu_locked, 0, 1);
        W2C_CALL(w2c_l4DialogOpen)(0);
        W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(320, 0x40, W2C_CALL(w2c_l4Text)(0x50, 0));
    }
    draw_pictures(other);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    for (int i = 0; i < 5; ++i) {
        int16_t count = l4_word(losses, 2 * i);
        if (count <= 0) continue;
        int16_t group = (int16_t)((own == other ? OWN_TEXTS : OTHER_TEXTS) + i);
        W2C_CALL(w2c_l4FormatCount)(work, W2C_CALL(w2c_l4Text)(group, count != 1), count);
        W2C_CALL(w2c_l4TextAtOwn)(0x90, (int16_t)(0xb1 + 35 * i), work);
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 80);
}

void w2c_setTriumphsDialogLooks(const uint8_t *shown)
{
    for (int16_t side = 0; side < 8; ++side) W2C_CALL(w2c_l4SetLook)(0x168 + side, side != l4_word(shown, 0));
    W2C_CALL(w2c_l4SetLook)(0x167, 1);
}

void w2c_selectTriumphsSide(int16_t side, uint8_t *shown)
{
    l4_put(shown, 0, side);
    W2C_CALL(w2c_l4DrawTriumphs)(1);
    W2C_CALL(w2c_l4TriumphLooks)();
}

void w2c_closeTriumphsDialog(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}
