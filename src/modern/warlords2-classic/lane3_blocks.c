#include "lane3_blocks.h"

#include "army_stack_dialogs.h"
#include "block_hooks.h"
#include "combat_dialogs.h"
#include "signpost_dialog.h"

/* 18a9:066e's hook is defined once, by fe_game_blocks.c. */
W2C_CALLEE(void, w2c_uiLookOriginal, (int16_t id, int16_t look));
W2C_CALLEE_HOOK(void, w2c_drawFightingOrderOriginal, (int16_t redraw))
W2C_CALLEE_HOOK(void, w2c_drawStackBonusOriginal, (int16_t redraw))

enum { SIDE = 0x110, FIGHT_ORDERS = 0x60b, DEFAULT_ORDER = 0x6f3 };

static int16_t word_at(const uint8_t *p)
{
    return (int16_t)(p[0] | p[1] << 8);
}

static void set_word(uint8_t *p, int16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

static void ui_look(void *context, int id, int look)
{
    (void)context;
    W2C_CALL(w2c_uiLookOriginal)((int16_t)id, (int16_t)look);
}

static void fight_draw(void *context, int redraw)
{
    (void)context;
    W2C_CALL(w2c_drawFightingOrderOriginal)((int16_t)redraw);
}

static void bonus_draw(void *context, int redraw)
{
    (void)context;
    W2C_CALL(w2c_drawStackBonusOriginal)((int16_t)redraw);
}

static const W2cButtonOps BUTTONS = {NULL, ui_look, NULL, NULL};
static const W2cDialogOps FIGHT_UI = {NULL, fight_draw, &BUTTONS};
static const W2cDialogOps BONUS_UI = {NULL, bonus_draw, &BUTTONS};

#define W2C_L3_UNUSED_UI (void)uiPtr, (void)uiHead, (void)border, (void)elems

static uint8_t *side_order(uint8_t *sc)
{
    return sc + FIGHT_ORDERS + W2C_FIGHT_TYPES * word_at(sc + SIDE);
}

void w2c_setFightingOrderLooksBlock(W2C_L3_UI, const uint8_t *selected)
{
    W2C_L3_UNUSED_UI;
    w2c_setFightingOrderLooks(word_at(selected), &BUTTONS);
}

/* One fighting-order handler on the blocks: the selected word in and out around it. */
typedef void (*FightHandler)(uint8_t *order, int16_t *selected, const W2cDialogOps *ui);

static void fight_block(FightHandler handler, uint8_t *sc, uint8_t *selected)
{
    int16_t value = word_at(selected);
    handler(side_order(sc), &value, &FIGHT_UI);
    set_word(selected, value);
}

void w2c_moveFightingOrderSlotEarlierBlock(W2C_L3_UI, uint8_t *sc, uint8_t *selected)
{
    W2C_L3_UNUSED_UI;
    fight_block(w2c_moveFightingOrderSlotEarlier, sc, selected);
}

void w2c_moveFightingOrderSlotLaterBlock(W2C_L3_UI, uint8_t *sc, uint8_t *selected)
{
    W2C_L3_UNUSED_UI;
    fight_block(w2c_moveFightingOrderSlotLater, sc, selected);
}

void w2c_selectOrSwapFightingOrderSlotBlock(int16_t rank, W2C_L3_UI, uint8_t *sc, uint8_t *selected)
{
    int16_t value = word_at(selected);
    W2C_L3_UNUSED_UI;
    w2c_selectOrSwapFightingOrderSlot(side_order(sc), &value, rank, &FIGHT_UI);
    set_word(selected, value);
}

void w2c_resetDefaultFightingOrderBlock(W2C_L3_UI, uint8_t *sc, uint8_t *selected)
{
    int16_t value = word_at(selected);
    W2C_L3_UNUSED_UI;
    w2c_resetDefaultFightingOrder(side_order(sc), sc + DEFAULT_ORDER, &value, &FIGHT_UI);
    set_word(selected, value);
}

void w2c_setStackBonusDialogLooksBlock(W2C_L3_UI, const uint8_t *top)
{
    W2C_L3_UNUSED_UI;
    w2c_setStackBonusDialogLooks(word_at(top), &BUTTONS);
}

typedef void (*BonusHandler)(int16_t *top, const W2cDialogOps *ui);

static void bonus_block(BonusHandler handler, uint8_t *top)
{
    int16_t value = word_at(top);
    handler(&value, &BONUS_UI);
    set_word(top, value);
}

void w2c_scrollStackBonusLineUpBlock(W2C_L3_UI, uint8_t *top)
{
    W2C_L3_UNUSED_UI;
    bonus_block(w2c_scrollStackBonusLineUp, top);
}

void w2c_scrollStackBonusLineDownBlock(W2C_L3_UI, uint8_t *top)
{
    W2C_L3_UNUSED_UI;
    bonus_block(w2c_scrollStackBonusLineDown, top);
}

void w2c_scrollStackBonusPageUpBlock(W2C_L3_UI, uint8_t *top)
{
    W2C_L3_UNUSED_UI;
    bonus_block(w2c_scrollStackBonusPageUp, top);
}

void w2c_scrollStackBonusPageDownBlock(W2C_L3_UI, uint8_t *top)
{
    W2C_L3_UNUSED_UI;
    bonus_block(w2c_scrollStackBonusPageDown, top);
}

void w2c_setStackGroupDialogLooksBlock(W2C_L3_UI, const uint8_t *count)
{
    W2C_L3_UNUSED_UI;
    w2c_setStackGroupDialogLooks(word_at(count), &BUTTONS);
}

void w2c_setSignpostDialogLooksBlock(W2C_L3_UI)
{
    W2C_L3_UNUSED_UI;
    w2c_setSignpostDialogLooks(&BUTTONS);
}
