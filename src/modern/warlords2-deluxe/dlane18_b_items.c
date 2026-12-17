#include "dlane18_b.h"

#include "assault.h"

#include <stdio.h>

/* The hero dialog's item lists (Deluxe 2.2.4, 8b30): carried items and items on the hero's square, taking and
   dropping them, and the redraw after a take or drop arrives. W3 0.10b War3/Herolst.cpp setupListInfo,
   applyListInfo, herolstEvent (LB_ITEMS / LB_GROUND) and msgTakeItem / msgDropItem. */

enum { LIST_CARRIED = 1, LIST_GROUND = 2, NO_SELECTION = -1, HERO_DIALOG_VIEW = 0x13 };
enum { NOTE_SIZE = 16, LINE_SIZE = 50 };
enum { ITEM_BATTLE = 1, ITEM_COMMAND = 2, ITEM_SPECIAL = 5, ITEM_MOVE = 6, ITEM_GOLD = 7, ITEM_COMMAND_ONE = 8 };
enum { STRV_STRENGTH = 9, STRV_COMMAND = 10 };

static const int16_t command_by_strength[L18B_MAX_STRENGTH + 1] = { 0, 0, 0, 0, 1, 1, 1, 2, 2, 3 };

static uint32_t item_at(int16_t item)
{
    return (uint32_t)(int32_t)(L18B_ITEMS + L18B_ITEM_SIZE * item);
}

static void fill_list(int16_t list, const uint8_t *lists, uint32_t items, uint32_t count, uint8_t *text)
{
    W2D_CALL(w2d_l18b_resetList)(list);
    for (int16_t i = 0; i < l18b_rd16(lists, count); ++i) {
        W2D_CALL(w2d_l18b_describeItem)(l18b_rd16(lists, items + (uint32_t)(2 * i)), text);
        W2D_CALL(w2d_l18b_appendList)(list, text);
        W2D_CALL(w2d_l18b_selectList)(list, NO_SELECTION);
    }
    W2D_CALL(w2d_l18b_finishList)(list, 0);
}

/* 2.2.4 8b30:058f, W3 setupListInfo and applyListInfo: the items the query found at the hero are split into those
   carried and those on the ground, and both list boxes are refilled. text is the 50-byte frame buffer. */
void w2d_listHeroDialogItems(uint8_t *lists, const int16_t *found_count, const uint8_t *found, const uint8_t *state,
                             uint8_t *text)
{
    l18b_wr16(lists, L18B_GROUND_COUNT, 0);
    l18b_wr16(lists, L18B_CARRIED_COUNT, 0);
    for (int16_t i = 0; i < *found_count; ++i) {
        const int16_t item = l18b_rd16(found, (uint32_t)(2 * i));
        const uint32_t list = state[item_at(item) + L18B_ITEM_PLACE] == L18B_CARRIED_ITEM ? L18B_CARRIED_COUNT
                                                                                           : L18B_GROUND_COUNT;
        const uint32_t first = list == L18B_CARRIED_COUNT ? L18B_CARRIED : L18B_GROUND;
        const int16_t n = l18b_rd16(lists, list);
        l18b_wr16(lists, first + (uint32_t)(2 * n), item);
        l18b_wr16(lists, list, (int16_t)(n + 1));
    }
    fill_list(LIST_CARRIED, lists, L18B_CARRIED, L18B_CARRIED_COUNT, text);
    fill_list(LIST_GROUND, lists, L18B_GROUND, L18B_GROUND_COUNT, text);
    l18b_wr16(lists, L18B_SELECTED, NO_SELECTION);
}

/* 2.2.4 8b30:069a: "name (bonus)" for a list line, into the caller's 50-byte buffer. note is the 16-byte bonus
   text in the frame, left as it was for other item types; special is the runtime text ds:0x8d8a (type 5). The
   original formats with Borland sprintf on the data-segment texts at ds:0x1d31..0x1d5c. */
void w2d_describeHeroItem(int16_t item, uint8_t *out, const uint8_t *state, const uint8_t *special, uint8_t *note)
{
    const uint8_t *record = state + item_at(item);
    const int bonus = (int8_t)record[L18B_ITEM_BONUS];
    char *text = (char *)note;
    if (record[L18B_ITEM_PLACE] == 0)
        snprintf(text, NOTE_SIZE, "sunk!");
    else if (record[L18B_ITEM_TYPE] == ITEM_COMMAND_ONE)
        snprintf(text, NOTE_SIZE, "com +1");
    else if (record[L18B_ITEM_TYPE] == ITEM_COMMAND)
        snprintf(text, NOTE_SIZE, "com +%d", bonus);
    else if (record[L18B_ITEM_TYPE] == ITEM_BATTLE)
        snprintf(text, NOTE_SIZE, "bat +%d", bonus);
    else if (record[L18B_ITEM_TYPE] == ITEM_SPECIAL)
        snprintf(text, NOTE_SIZE, (const char *)special);
    else if (record[L18B_ITEM_TYPE] == ITEM_MOVE)
        snprintf(text, NOTE_SIZE, "move");
    else if (record[L18B_ITEM_TYPE] == ITEM_GOLD)
        snprintf(text, NOTE_SIZE, "gold +%d", bonus);
    snprintf((char *)out, LINE_SIZE, "%s (%s)", (const char *)record, text);
}

static uint32_t hero_far(const uint8_t *dialog, const uint8_t *lists)
{
    return L18B_FAR(L18B_ARMY_SEGMENT, l18b_record(l18b_hero(dialog, lists)));
}

static int16_t selected_item(const uint8_t *lists, uint32_t items)
{
    return l18b_rd16(lists, (uint32_t)(int32_t)(items + 2 * l18b_rd16(lists, L18B_SELECTED)));
}

/* 2.2.4 8b30:0981, W3 ccDropItem: the selected carried item. */
void w2d_heroDialogDropItem(const uint8_t *dialog, const uint8_t *lists)
{
    W2D_CALL(w2d_l18b_sendDrop)(hero_far(dialog, lists), selected_item(lists, L18B_CARRIED));
}

/* 2.2.4 8b30:09b2, W3 ccTakeItem: the selected item on the ground. */
void w2d_heroDialogTakeItem(const uint8_t *dialog, const uint8_t *lists)
{
    W2D_CALL(w2d_l18b_sendTake)(hero_far(dialog, lists), selected_item(lists, L18B_GROUND));
}

/* After a take or drop has been applied: when the dialog shows that hero its lists and strength and command are
   redone, otherwise the army's map square is redrawn if it can be seen. */
static void after_item_move(int16_t offset, int16_t segment, const uint8_t *dialog, const uint8_t *lists,
                            const uint8_t *armies, uint8_t *text, int16_t strength_text, int16_t command_text)
{
    const uint32_t far = hero_far(dialog, lists);
    if (W2D_CALL(w2d_l18b_viewId)() == HERO_DIALOG_VIEW && (uint16_t)segment == (uint16_t)(far >> 16)
        && (uint16_t)offset == (uint16_t)far) {
        W2D_CALL(w2d_l18b_listItems)();
        const uint8_t *hero = armies + (uint16_t)((uint16_t)far - L18B_ARMY_BANK);
        int16_t strength = (int16_t)((int8_t)hero[8] + W2D_CALL(w2d_l18b_dialogStrength)(far));
        if (strength > L18B_MAX_STRENGTH)
            strength = L18B_MAX_STRENGTH;
        const int16_t command = (int16_t)(command_by_strength[strength] + W2D_CALL(w2d_l18b_dialogCommand)(far));
        W2D_CALL(w2d_l18b_formatNumber)(text, L18B_DATA(strength_text), W2D_CALL(w2d_l18b_dialogStrength)(far));
        W2D_CALL(w2d_l18b_setStrvText)(STRV_STRENGTH, text);
        W2D_CALL(w2d_l18b_formatNumber)(text, L18B_DATA(command_text), command);
        W2D_CALL(w2d_l18b_setStrvText)(STRV_COMMAND, text);
        W2D_CALL(w2d_l18b_notifyView)();
        W2D_CALL(w2d_l18b_refresh)();
        return;
    }
    const uint8_t *army = armies + (uint16_t)((uint16_t)offset - L18B_ARMY_BANK);
    if (W2D_CALL(w2d_l18b_canSelect)(l18b_rd16(army, 0), l18b_rd16(army, 2)))
        W2D_CALL(w2d_l18b_drawSquare)(l18b_rd16(army, 0), l18b_rd16(army, 2), 0);
}

/* 2.2.4 8b30:09e3, W3 msgTakeItem: the take (89e7:071c), then the dialog's redraw. text is the 20-byte frame
   buffer. */
void w2d_heroDialogItemTaken(int16_t offset, int16_t segment, int16_t item, const uint8_t *dialog,
                             const uint8_t *lists, const uint8_t *armies, uint8_t *text)
{
    W2D_CALL(w2d_l18b_takeItem)(L18B_FAR(segment, offset), item);
    after_item_move(offset, segment, dialog, lists, armies, text, 0x1d64, 0x1d68);
}

/* 2.2.4 8b30:0b50, W3 msgDropItem: the drop (89e7:079b), then the dialog's redraw. */
void w2d_heroDialogItemDropped(int16_t offset, int16_t segment, int16_t item, const uint8_t *dialog,
                               const uint8_t *lists, const uint8_t *armies, uint8_t *text)
{
    W2D_CALL(w2d_l18b_dropItem)(L18B_FAR(segment, offset), item);
    after_item_move(offset, segment, dialog, lists, armies, text, 0x1d6c, 0x1d70);
}

/* 2.2.4 8b30:090a: the dialog's own copy of the strength items sum, the live w2d_heroItemStrength
   (battle_casualties.c) on the army number w2d_armyNumber (76ab:004c) gives for the far record. */
int16_t w2d_heroItemStrengthArmyBlocks(int16_t offset, int16_t segment, const uint8_t *state)
{
    return w2d_heroItemStrength(state, W2D_CALL(w2d_l18b_armyNumber)(L18B_FAR(segment, offset)));
}

/* 2.2.4 8b30:087e: likewise the command items sum, the live w2d_heroItemCommand. */
int16_t w2d_heroItemCommandArmyBlocks(int16_t offset, int16_t segment, const uint8_t *state)
{
    return w2d_heroItemCommand(state, W2D_CALL(w2d_l18b_armyNumber)(L18B_FAR(segment, offset)));
}
