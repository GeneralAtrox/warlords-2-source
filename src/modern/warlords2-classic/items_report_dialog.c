#include "items_report_dialog.h"
#include "lane4_calls.h"

enum { FIRST_ITEM = 8, ITEMS = 14, ITEM_BYTES = 29, KIND = 20, STRENGTH = 21 };

void w2c_openItemsReportDialog(uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(4);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(0x23);
    W2C_CALL(w2c_l4DrawItems)();
    W2C_CALL(w2c_l4ItemsLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

static int comes_before(const uint8_t *a, const uint8_t *b)
{
    if (a[KIND] != b[KIND]) return (int8_t)a[KIND] < (int8_t)b[KIND];
    return (int8_t)a[STRENGTH] < (int8_t)b[STRENGTH];
}

/* What an item does, as the STRING group 0xa7 counts it; -1 keeps the line before's. */
static int effect_text(int kind)
{
    switch (kind) {
    case 1: return 1;
    case 2: return 2;
    case 5: return 3;
    case 6: return 4;
    case 7: return 5;
    default: return -1;
    }
}

void w2c_drawItemsReportDialog(const uint8_t *items, uint8_t *message)
{
    const uint8_t *order[ITEMS];
    int16_t effect = 0;
    for (int i = 0; i < ITEMS; ++i) {
        const uint8_t *item = items + ITEM_BYTES * (FIRST_ITEM + i);
        int at = i;
        for (; at > 0 && comes_before(item, order[at - 1]); --at) order[at] = order[at - 1];
        order[at] = item;
    }
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(320, 0x34, W2C_CALL(w2c_l4Text)(0xa6, 0));
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(320, 0x17e, W2C_CALL(w2c_l4Text)(0xa7, 0));
    W2C_CALL(w2c_l4Font)(2, 7, 0, 3);
    for (int i = 0; i < ITEMS; ++i) {
        int16_t y = (int16_t)(0x5a + 20 * i);
        int found = effect_text((int8_t)order[i][KIND]);
        W2C_CALL(w2c_l4TextRightOwn)(0x130, y, order[i]);
        if (found >= 0) effect = (int16_t)found;
        W2C_CALL(w2c_l4FormatWord)(message, W2C_CALL(w2c_l4Text)(0xa7, effect), (int8_t)order[i][STRENGTH]);
        W2C_CALL(w2c_l4TextAtOwn)(0x150, y, message);
    }
}

void w2c_setItemsReportLooks(void)
{
    W2C_CALL(w2c_l4SetLook)(0x1f0, 1);
    W2C_CALL(w2c_l4SetLook)(0x1ef, 1);
}

void w2c_closeItemsReportDialog(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_showItemsReportHelp(void)
{
    W2C_CALL(w2c_l4HelpPages)(W2C_CALL(w2c_l4FileText)(0x45, 0));
    W2C_CALL(w2c_l4ItemsLooks)();
}
