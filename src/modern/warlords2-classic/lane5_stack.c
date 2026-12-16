#include "lane5_calls.h"
#include "combat_dialogs.h"
#include <string.h>

/* Only occupied positions are backed up. Leave unused slots untouched. */
static void copy_panel(uint8_t *to, const uint8_t *from, int16_t count)
{
    if (count < 0 || count > 8) return;
    memcpy(to, from, 2);
    for (int i = 0; i < 3; ++i)
        memcpy(to + 2 + 16 * i, from + 2 + 16 * i, 2u * (unsigned)count);
    memcpy(to + 50, from + 50, 4u * (unsigned)count);
}

/* 89e0:0c9c */
void w2c_openStackGroupDialog(const uint8_t *leader, uint8_t *count, uint8_t *oldCount,
    uint8_t *panel, uint8_t *saved, uint8_t *menu)
{
    if (!l4_long(leader, 0)) return;
    l4_put(oldCount, 0, l4_word(count, 0));
    copy_panel(saved, panel, l4_word(count, 0));
    W2C_CALL(w2c_l5DrawStack)(1, 0, -1);
    l4_put(menu, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(18);
    W2C_CALL(w2c_l5GroupLooks)();
}

/* 89e0:14fd */
void w2c_cancelStackGroupDialog(uint8_t *count, uint8_t *oldCount, uint8_t *panel, uint8_t *saved)
{
    l4_put(count, 0, l4_word(oldCount, 0));
    copy_panel(panel, saved, l4_word(count, 0));
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l5StartGame)(0, 0);
    W2C_CALL(w2c_l4MouseShow)();
}

/* 89e0:14d3 */
void w2c_applyStackGroupDialog(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l5StartGame)(0, 0);
    W2C_CALL(w2c_l5Apply)(0);
    W2C_CALL(w2c_l5PanelDraw)();
    W2C_CALL(w2c_l4MouseShow)();
}

/* 89e0:1eaf */
void w2c_closeStackBonusDialog(const uint8_t *order)
{
    W2C_CALL(w2c_l4FreeText)(l4_long(order, 0));
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}

/* 89e0:1e3b */
void w2c_openStackBonusDialog(uint8_t *menu, const uint8_t *side, const uint8_t *ranks,
    uint8_t *top, uint8_t *order, uint8_t *types)
{
    l4_put(top, 0, 0);
    uint32_t list = W2C_CALL(w2c_l4TextMemory)(58);
    l4_putLong(order, 0, list);
    if (!list) return;
    const uint8_t *rank = ranks + 29 * l4_word(side, 0);
    for (int i = 0; i < 29; ++i)
        l4_put(types, 2 * rank[i], i);
    W2C_CALL(w2c_l4DialogOpen)(0);
    l4_put(menu, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(34);
    W2C_CALL(w2c_l5DrawBonus)(0);
    W2C_CALL(w2c_l5BonusLooks)();
}

/* Use Lane 3's scroll logic directly. The redraw must observe the updated
 * top row before the five button looks are recomputed. */
static void bonus_redraw(void *context, int partial)
{
    (void)context;
    W2C_CALL(w2c_l5DrawBonus)((int16_t)partial);
}

static void set_look(void *context, int button, int look)
{
    (void)context;
    W2C_CALL(w2c_l4SetLook)((int16_t)button, (int16_t)look);
}

static const W2cButtonOps looks = {NULL, set_look, NULL, NULL};
static const W2cDialogOps bonus_ui = {NULL, bonus_redraw, &looks};

/* 89e0:1ed3 */
void w2c_scrollStackBonusLineUpBlocks(int16_t *top)
{
    w2c_scrollStackBonusLineUp(top, &bonus_ui);
}

/* 89e0:1ee9 */
void w2c_scrollStackBonusLineDownBlocks(int16_t *top)
{
    w2c_scrollStackBonusLineDown(top, &bonus_ui);
}

/* 89e0:1eff */
void w2c_scrollStackBonusPageUpBlocks(int16_t *top)
{
    w2c_scrollStackBonusPageUp(top, &bonus_ui);
}

/* 89e0:1f26 */
void w2c_scrollStackBonusPageDownBlocks(int16_t *top)
{
    w2c_scrollStackBonusPageDown(top, &bonus_ui);
}
