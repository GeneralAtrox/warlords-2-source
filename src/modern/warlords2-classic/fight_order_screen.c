#include "fight_order_screen.h"
#include "combat_dialogs.h"
#include "lane7_calls.h"
#include <string.h>

W2C_CALLEE(void, w2c_drawFightingOrderOriginal, (int16_t redraw)); /* 6a89:0e4a; its hook is in lane3_blocks.c */

enum { FIGHT_ORDERS = 0x60b, NOTHING = -1, DIALOG = 11, SCREEN = 26, TEXTS = 0x7f, MIDDLE = 320 };
enum { LINE_BYTES = 0x50, TYPE_BYTES = 0x3e, TYPE_A = 0x16, TYPE_B = 0x18, TYPE_C = 0x1a, TYPE_D = 0x1c };
#define RANK_FORMAT 0x31250d5cu /* "%d." */

static int order_at(const uint8_t *scenario)
{
    return FIGHT_ORDERS + W2C_FIGHT_TYPES * l4_word(scenario, SCN_SIDE);
}

void w2c_openFightingOrderDialog(uint8_t *menu_locked, const uint8_t *scenario, uint8_t *selected, uint8_t *saved,
    uint8_t *saved_order)
{
    W2C_CALL(w2c_l4DialogOpen)(DIALOG);
    l4_put(selected, 0, NOTHING);
    l4_putLong(saved, 0, W2C_CALL(w2c_l7OrderMemory)(W2C_FIGHT_TYPES));
    memcpy(saved_order, scenario + order_at(scenario), W2C_FIGHT_TYPES);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_drawFightingOrderOriginal)(0);
    W2C_CALL(w2c_l4UseScreen)(SCREEN);
    W2C_CALL(w2c_l7FightLooks)();
}

static void heading(const uint8_t *scenario, uint8_t *line)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(MIDDLE, 0x40, W2C_CALL(w2c_l4Text)(TEXTS, 0));
    W2C_CALL(w2c_l4Shield)(side, 0, L4_SCREEN, 0x58, 0x40);
    W2C_CALL(w2c_l4Shield)(side, 0, L4_SCREEN, 0x200, 0x40);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4FormatOneFar)(line, W2C_CALL(w2c_l4Text)(TEXTS, 1), L4_SCENARIO + (uint32_t)(SCN_NAME_BYTES * side));
    W2C_CALL(w2c_l4TextCentredOwn)(MIDDLE, 0x68, line);
    for (int16_t i = 0; i < 3; ++i)
        W2C_CALL(w2c_l4TextCentred)(MIDDLE, 0x15c + 20 * i, W2C_CALL(w2c_l4Text)(TEXTS, 2 + i));
}

void w2c_drawFightingOrderDialog(int16_t again, const uint8_t *scenario, const uint8_t *selected, uint8_t *work)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    W2C_CALL(w2c_l4MouseHide)();
    if (!again) heading(scenario, work);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    for (int16_t i = 0; i < W2C_FIGHT_SHOWN; ++i) {
        int16_t x = i % 4 * 0x78, y = i / 4 * 0x1f;
        int16_t type = (int16_t)w2c_fightingOrderFind(scenario + order_at(scenario), i);
        W2C_CALL(w2c_l4ArmySprite)(type, side, L4_SCREEN, x + 0x58, y + 0x80, 0, 0, 0, 0,
            l4_word(selected, 0) == i ? side + 2 : 1, 0, 0);
        if (again) continue;
        W2C_CALL(w2c_l4FormatCount)(work, RANK_FORMAT, i + 1);
        W2C_CALL(w2c_l4TextAtOwn)(x + 0x80, y + 0x86, work);
    }
    memset(work, 0, LINE_BYTES);
    W2C_CALL(w2c_l4MouseShow)();
}

static void close_dialog(const uint8_t *saved)
{
    W2C_CALL(w2c_l4Free)(l4_long(saved, 0));
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RunGame)(0, 0);
}

void w2c_acceptFightingOrderDialog(const uint8_t *saved)
{
    close_dialog(saved);
}

void w2c_cancelFightingOrderDialog(uint8_t *scenario, const uint8_t *saved, const uint8_t *saved_order)
{
    memcpy(scenario + order_at(scenario), saved_order, W2C_FIGHT_TYPES);
    close_dialog(saved);
}

void w2c_inspectFightingOrderSlotArmy(int16_t rank, int16_t x, int16_t y, const uint8_t *popup_open,
    const uint8_t *scenario, uint8_t *work)
{
    if (l4_word(popup_open, 0)) return;
    int16_t type = (int16_t)w2c_fightingOrderFind(scenario + order_at(scenario), rank);
    W2C_CALL(w2c_l7ArmyType)(type, work);
    W2C_CALL(w2c_l7TypePopup)(type, l4_word(work, TYPE_B), l4_word(work, TYPE_A), l4_word(work, TYPE_C),
        l4_word(work, TYPE_D), x, y);
    memset(work, 0, TYPE_BYTES);
}
