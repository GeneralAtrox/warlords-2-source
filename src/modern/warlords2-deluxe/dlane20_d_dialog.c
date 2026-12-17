#include "dlane20_d.h"

/* The quest reward dialog (0x1a) of Deluxe 2.2.4, segment 9fbe: opening and running it (165e), its text (1722)
   and closing it (199b). Its handlers are the overlay stubs 4487:0039..004d. */

enum { DIALOG = 0x1a, HANDLERS = 0x4487, TEXT_DONE = 0x1d, TEXT_RUIN = 0x1e, TEXT_ITEM = 0x1f, TEXT_PRIZE = 0x20,
       TITLE_FORMAT = 0x24a6, GOLD_WORD = 0x24b1, STRAT_COLOUR = 0x39 };
enum { REWARD_ITEM = 0, REWARD_RUIN = 1, REWARD_GOLD = 2, REWARD_ALLIES = 3 };

/* 2.2.4 9fbe:165e: marks the dialog shown (ds:0x9816), opens dialog 0x1a, sets its text (1722), centres the view
   on the quest hero, then runs it until it closes. */
void w2d_showQuestRewardDialog(int16_t kind, int16_t value, const uint8_t *state, const uint8_t *armies,
                               uint8_t *shown)
{
    *shown = 1;
    W2D_CALL(w2d_l20_d_openDialog)(DIALOG, L20D_FAR(HANDLERS, 0x48), L20D_FAR(HANDLERS, 0x4d),
                                   L20D_FAR(HANDLERS, 0x39), L20D_FAR(HANDLERS, 0x3e), L20D_FAR(HANDLERS, 0x43));
    W2D_CALL(w2d_l20_d_initView)(0, 0, 0, 0);
    W2D_CALL(w2d_l20_d_setText)(kind, value);
    const uint8_t *hero = l20d_quest_hero(state, armies);
    W2D_CALL(w2d_l20_d_centreView)(l20d_rd16(hero, 0), l20d_rd16(hero, 2), 1);
    W2D_CALL(w2d_l20_d_drawView)(0, 0);
    W2D_CALL(w2d_l20_d_notifyView)();
    W2D_CALL(w2d_l20_d_eventPump)();
    W2D_CALL(w2d_l20_d_closeDialog)();
}

/* Text lines 5 and 6 of the reward: string group `group`, lines 0 and 1. */
static void prize_lines(int16_t strings, int16_t group)
{
    W2D_CALL(w2d_l20_d_setStrv)(5, W2D_CALL(w2d_l20_d_stringText)(strings, group, 0));
    W2D_CALL(w2d_l20_d_setStrv)(6, W2D_CALL(w2d_l20_d_stringText)(strings, group, 1));
}

/* 2.2.4 9fbe:1722: the dialog's text (table 9fbe:1993): the title "%s's Quest" with the hero's name, a rule, the
   two "quest done" lines, then by reward: the ruin's name with a line from the hero to it on the small map, the
   item's name, or line 2 of group 0x20 formatted with the count and the ally type's name or "gold". text is the
   original's line buffer (bp-0x5c), text_far its far address. */
void w2d_setQuestRewardText(int16_t kind, int16_t value, const uint8_t *state, const uint8_t *armies,
                            const int16_t *strings, const int16_t *ally_type, uint8_t *text, uint32_t text_far)
{
    const uint8_t *hero = l20d_quest_hero(state, armies);
    int32_t ruin = L20D_RUINS + L20D_RUIN_SIZE * value;
    uint32_t name, format;
    W2D_CALL(w2d_l20_d_format)(text, L20D_FAR(L20D_DATA_SEG, TITLE_FORMAT), l20d_name_far(hero), 0);
    W2D_CALL(w2d_l20_d_setStrv)(1, text_far);
    W2D_CALL(w2d_l20_d_rule)(0x12c, 0x5f, 0xa0);
    W2D_CALL(w2d_l20_d_setStrv)(2, W2D_CALL(w2d_l20_d_stringText)(*strings, TEXT_DONE, 0));
    W2D_CALL(w2d_l20_d_setStrv)(3, W2D_CALL(w2d_l20_d_stringText)(*strings, TEXT_DONE, 1));
    switch (kind) {
    case REWARD_RUIN:
        prize_lines(*strings, TEXT_RUIN);
        W2D_CALL(w2d_l20_d_setStrv)(7, L20D_FAR(L20D_STATE_SEG, ruin + L20D_RUIN_NAME));
        W2D_CALL(w2d_l20_d_stratLine)(l20d_rd16(hero, 0), l20d_rd16(hero, 2), l20d_rd16(state, ruin),
                                      l20d_rd16(state, ruin + 2), STRAT_COLOUR);
        W2D_CALL(w2d_l20_d_ruinPoint)(value, STRAT_COLOUR);
        W2D_CALL(w2d_l20_d_ruinBox)(value, STRAT_COLOUR);
        break;
    case REWARD_ITEM:
        prize_lines(*strings, TEXT_ITEM);
        W2D_CALL(w2d_l20_d_setStrv)(7, L20D_FAR(L20D_STATE_SEG, L20D_ITEMS + L20D_ITEM_SIZE * value));
        break;
    case REWARD_ALLIES:
        prize_lines(*strings, TEXT_PRIZE);
        name = W2D_CALL(w2d_l20_d_allyName)(*ally_type);
        format = W2D_CALL(w2d_l20_d_stringText)(*strings, TEXT_PRIZE, 2);
        W2D_CALL(w2d_l20_d_format)(text, format, (uint16_t)value, name);
        W2D_CALL(w2d_l20_d_setStrv)(7, text_far);
        break;
    case REWARD_GOLD:
        prize_lines(*strings, TEXT_PRIZE);
        format = W2D_CALL(w2d_l20_d_stringText)(*strings, TEXT_PRIZE, 2);
        W2D_CALL(w2d_l20_d_format)(text, format, (uint16_t)value, L20D_FAR(L20D_DATA_SEG, GOLD_WORD));
        W2D_CALL(w2d_l20_d_setStrv)(7, text_far);
        break;
    default:
        break;
    }
}

/* 2.2.4 9fbe:199b: closes the dialog, gathers the armies on the selected army's square (ds:0x8048) into the group
   ds:0x804c, picks and selects it when there is any, refreshes, and runs the quest's follow-up routine (the far
   pointer ds:0x9819) when there is one. count is the original's local (bp-2) the gathering fills. */
void w2d_closeQuestRewardDialog(const uint8_t *armies, const uint8_t *selected, uint8_t *group, uint8_t *count,
                                const uint8_t *callback)
{
    W2D_CALL(w2d_l20_d_closeDialog)();
    const uint8_t *army = armies + (uint16_t)((uint16_t)l20d_rd16(selected, 0) - L20D_ARMY_BASE);
    uint32_t list = W2D_CALL(w2d_l20_d_collect)(l20d_rd16(army, 0), l20d_rd16(army, 2), count);
    l20d_wr16(group, 0, (int16_t)list);
    l20d_wr16(group, 2, (int16_t)(list >> 16));
    if (l20d_rd16(count, 0) > 0) {
        W2D_CALL(w2d_l20_d_sortGroup)(l20d_rd16(count, 0), 0);
        W2D_CALL(w2d_l20_d_selectGroup)((uint32_t)(uint16_t)l20d_rd16(group, 0) |
                                        (uint32_t)(uint16_t)l20d_rd16(group, 2) << 16);
    }
    W2D_CALL(w2d_l20_d_refresh)(1, 1, 1);
    if (l20d_rd16(callback, 0) != 0 || l20d_rd16(callback, 2) != 0)
        W2D_CALL(w2d_l20_d_questCallback)();
}
