#include <stdio.h>
#include <string.h>

#include "dlane3_calls.h"
#include "dlane3_info.h"
#include "dlane3_list.h"

enum { ROWS = 6, ROW_HEIGHT = 30, TYPES = 29, RECORD = 62, REPAINT = 1 };
#define LIST_HANDLER(offset) (0x43470000u | (offset))

void w2d_openArmyTypeList(uint8_t *top, const uint8_t *side, const uint8_t *state, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record)
{
    l3_put(top, 0, 0);
    W2D_CALL(w2d_l3_openDialog)(0xd, LIST_HANDLER(0x34), LIST_HANDLER(0x39), LIST_HANDLER(0x25), LIST_HANDLER(0x2a),
        LIST_HANDLER(0x2f));
    W2D_CALL(w2d_l3_scrollRange)(1, 0, 0x15);
    W2D_CALL(w2d_l3_scrollPage)(1, 6);
    w2d_drawArmyTypeList(0, top, side, state, abilities, ability_rects, scratch, record);
    W2D_CALL(w2d_l3_notifyView)();
}

void w2d_armyTypeListLegal(void)
{
    W2D_CALL(w2d_l3_setButton)(1, 0);
    W2D_CALL(w2d_l3_refresh)();
}

int16_t w2d_armyTypeListEvent(const uint8_t *event, uint8_t *top, const uint8_t *side, const uint8_t *state,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record)
{
    switch (l3_word(event, 0)) {
    case 5:
        if (l3_word(event, 2) == 0xf1) W2D_CALL(w2d_l3_helpKey)();
        break;
    case 9:
        if (l3_word(event, 2) == 1) w2d_closeArmyTypeList();
        break;
    case 15:
        w2d_scrollArmyTypeList(l3_word(event, 6), top, side, state, abilities, ability_rects, scratch, record);
        break;
    default:
        break;
    }
    return 0;
}

void w2d_armyTypeListCursor(void)
{
    W2D_CALL(w2d_l3_cursor)(1);
}

void w2d_armyTypeListPrePost(int16_t message)
{
    if (message == 2) W2D_CALL(w2d_l3_help)(0xd);
    else if (message == 16) W2D_CALL(w2d_l3_notifyView)();
}

void w2d_armyTypeListDraw(void)
{
}

void w2d_closeArmyTypeList(void)
{
    W2D_CALL(w2d_l3_closeDialog)();
    W2D_CALL(w2d_l3_redrawMain)(0, 0, 0);
}

void w2d_scrollArmyTypeList(int16_t row, uint8_t *top, const uint8_t *side, const uint8_t *state,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record)
{
    if (l3_word(top, 0) == row) return;
    l3_put(top, 0, row);
    w2d_drawArmyTypeList(REPAINT, top, side, state, abilities, ability_rects, scratch, record);
    W2D_CALL(w2d_l3_notifyView)();
}

/* The army type that stands at a place in the side's order; 0 when none does. */
static int16_t type_at(const uint8_t *state, int16_t side, int place)
{
    for (int16_t type = 0; type < TYPES; type++)
        if ((int8_t)state[0x60b + TYPES * side + type] == place) return type;
    return 0;
}

static void draw_number(uint8_t *scratch, int16_t value, int16_t x, int16_t y)
{
    snprintf((char *)scratch, 16, "%d", value);
    W2D_CALL(w2d_l3_textAtOwn)(3, x, y, scratch, 0x7f, 0x23, 0x28, 0x20, 0);
}

void w2d_drawArmyTypeList(uint8_t again, const uint8_t *top, const uint8_t *side, const uint8_t *state,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *scratch, uint8_t *record)
{
    int16_t me = l3_word(side, 0);
    if (again) W2D_CALL(w2d_l3_restoreArea)(0x26, 0x6c, 0x1cc, 0x122);
    for (int16_t row = 0; row < ROWS; row++) {
        int16_t y = (int16_t)(row * ROW_HEIGHT + 0x6e), type = type_at(state, me, l3_word(top, 0) + row);
        W2D_CALL(w2d_l3_army)(type, me, 0, 0x28, y, 0, 0, 0, 0, (int16_t)(me + 2), 0, 0);
        W2D_CALL(w2d_l3_typeRecord)(type, record);
        W2D_CALL(w2d_l3_textAtOwn)(3, 0x50, (int16_t)(y + 5), record + 2, 0x7f, 0x23, 0x28, 0x20, 0);
        draw_number(scratch, l3_word(record, 0x16), 0xc4, (int16_t)(y + 5));
        draw_number(scratch, l3_word(record, 0x1c), 0xf0, (int16_t)(y + 5));
        w2d_drawArmyAbility(abilities, ability_rects, type, 0x108, (int16_t)(y + 5));
        W2D_CALL(w2d_l3_textAt)(3, 0x138, (int16_t)(y + 6), W2D_CALL(w2d_l3_typeText)(type, 0, 0), 0x7f, 0x23,
            0x28, 0x20, 0);
    }
    memset(record, 0, RECORD);
}
