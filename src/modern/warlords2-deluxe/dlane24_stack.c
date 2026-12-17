#include <stdio.h>
#include <string.h>

#include "dlane24_stack.h"

/* The stack dialog of Deluxe 2.2.4 (segment aeed, dialog 0x10): the armies of the selected group's square with
   names, strengths, moves and bonuses, grouped anew before OK. Also the panel's help popups. */

enum { DIALOG = 0x10, BUTTON_OK = 1, BUTTON_CANCEL, BUTTON_JOIN, BUTTON_SPLIT, BUTTON_BRACKET };
enum { LINE_LIMIT = 1, LINE_NAME = 2, LINE_STRENGTH = 0xa, LINE_BONUS = 0x12, LINE_MOVES = 0x1a, LINE_SPECIAL = 0x22 };
enum { EVENT_AREA = 0xb, HELP_CLICK = 2, STRENGTH_MAX = 9, HERO_NAMES = 0x223 };

static void copy_places(uint8_t *stack, int16_t to, int16_t from, int16_t count)
{
    const int16_t step = (int16_t)(to - from);
    static const struct { int16_t at, size; } parts[4] = {
        { L24_BRACKET, 2 }, { L24_MARK, 1 }, { L24_GROUP, 2 }, { L24_ARMY, 4 }
    };
    static const int16_t saved[4] = { L24_SAVED_BRACKET, L24_SAVED_MARK, L24_SAVED_GROUP, L24_SAVED_ARMY };
    for (int16_t i = 0; i < 4 && count > 0; ++i) {
        uint8_t *live = stack + parts[i].at, *copy = stack + saved[i];
        memcpy(step > 0 ? live : copy, step > 0 ? copy : live, (size_t)(parts[i].size * count));
    }
    l24_wr16(stack, to, l24_rd16(stack, from));
}

/* 2.2.4 aeed:116c */
void w2d_openStackGroupDialog(const uint32_t *selected, uint8_t *stack, const int16_t *count, int16_t *saved_count)
{
    if (*selected == 0)
        return;
    *saved_count = *count;
    copy_places(stack, L24_SAVED_TOP, L24_TOP, *count);
    W2D_CALL(w2d_l24_drawStackDialog)(1, 0, -1);
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 aeed:1946: the OK button. */
void w2d_applyStackGroupDialog(void)
{
    W2D_CALL(w2d_l24_closeDialog)();
    W2D_CALL(w2d_l24_applyPortraits)(0);
    W2D_CALL(w2d_l24_drawPanel)();
}

/* 2.2.4 aeed:195b: the Cancel button. */
void w2d_cancelStackGroupDialog(uint8_t *stack, int16_t *count, const int16_t *saved_count)
{
    *count = *saved_count;
    copy_places(stack, L24_TOP, L24_SAVED_TOP, *count);
    W2D_CALL(w2d_l24_closeDialog)();
}

/* 2.2.4 aeed:1b74: the brackets' buttons: none where no group starts, lit for the selected group. */
void w2d_stackDialogLegal(const uint8_t *stack, const int16_t *count)
{
    const int16_t many = *count > 1 ? L24_BUTTON_UP : L24_BUTTON_OFF;
    W2D_CALL(w2d_l24_setButton)(BUTTON_SPLIT, many);
    W2D_CALL(w2d_l24_setButton)(BUTTON_JOIN, many);
    for (int16_t i = 0; i < L24_PLACES; ++i) {
        const int16_t button = (int16_t)(BUTTON_BRACKET + i), bracket = l24_rd16(stack, L24_BRACKET + 2 * i);
        if (i < *count && bracket != L24_BRACKET_NONE) {
            W2D_CALL(w2d_l24_setButton)(button, bracket ? L24_BUTTON_LIT : L24_BUTTON_UP);
            W2D_CALL(w2d_l24_markButton)(button);
        } else {
            W2D_CALL(w2d_l24_eraseButton)(button);
        }
    }
    for (int16_t i = 0; i < *count; ++i)
        W2D_CALL(w2d_l24_enableArea)((int16_t)(i + 1));
    for (int16_t i = *count; i < L24_PLACES; ++i)
        W2D_CALL(w2d_l24_disableArea)((int16_t)(i + 1));
    W2D_CALL(w2d_l24_setButton)(BUTTON_OK, L24_BUTTON_UP);
    W2D_CALL(w2d_l24_setButton)(BUTTON_CANCEL, L24_BUTTON_UP);
    W2D_CALL(w2d_l24_refresh)();
}

/* 2.2.4 aeed:1c47: the dialog's events: a click on an army toggles it, the right button asks for help. */
int16_t w2d_stackDialogEvent(int16_t *event)
{
    const int16_t message = event[1];
    switch (event[0]) {
    case L24_EVENT_KEY:
        if (message == L24_KEY_CAPTURE)
            W2D_CALL(w2d_l24_capture)();
        break;
    case L24_EVENT_BUTTON:
        if (message == BUTTON_OK)
            W2D_CALL(w2d_l24_acceptStack)();
        else if (message == BUTTON_CANCEL)
            W2D_CALL(w2d_l24_cancelStack)();
        else if (message == BUTTON_JOIN)
            W2D_CALL(w2d_l24_joinStack)();
        else if (message == BUTTON_SPLIT)
            W2D_CALL(w2d_l24_splitStack)();
        else if (message >= BUTTON_BRACKET && message < BUTTON_BRACKET + L24_PLACES)
            W2D_CALL(w2d_l24_selectSubgroup)((int16_t)(message - BUTTON_BRACKET));
        break;
    case EVENT_AREA:
        if (event[3] == HELP_CLICK && event[4] == 0) {
            event[0] = L24_EVENT_HELP;
            return w2d_stackDialogEvent(event);
        }
        W2D_CALL(w2d_l24_toggleArmy)((int16_t)(W2D_CALL(w2d_l24_areaAt)(event[7], event[8]) - 1));
        break;
    case L24_EVENT_HELP:
        W2D_CALL(w2d_l24_viewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 aeed:1d44 */
void w2d_stackDialogCursor(void)
{
    W2D_CALL(w2d_l24_setCursor)(1);
}

/* 2.2.4 aeed:1d51 */
void w2d_stackDialogPrePost(int16_t phase)
{
    if (phase == L24_PHASE_OPENED)
        W2D_CALL(w2d_l24_dropShadow)(DIALOG);
    else if (phase == L24_PHASE_REDRAW)
        W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 aeed:1d9d: an empty callback. */
void w2d_stackDialogDraw(void)
{
}

/* The badge of how an army travels, as a place in the layout, or 0. */
static int16_t travel_badge(const uint8_t *army, const uint8_t *type)
{
    if (type[L24_TYPE_FLIES]
        || ((int8_t)army[L24_ARMY_TYPE] == L24_TYPE_HERO && W2D_CALL(w2d_l24_flightItems)(army)))
        return L24_BADGE_FLIES;
    if (l24_rd16(army, L24_ARMY_FLAGS) & L24_FLAG_SHIP)
        return L24_BADGE_SHIP;
    if (type[L24_TYPE_FIRST])
        return type[L24_TYPE_SECOND] ? L24_BADGE_BOTH : L24_BADGE_FIRST;
    return type[L24_TYPE_SECOND] ? L24_BADGE_SECOND : 0;
}

static void draw_rect(int16_t picture, const uint8_t *rect, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l24_transScreen)(picture, l24_rd16(rect, 0), l24_rd16(rect, 2), l24_rd16(rect, 4),
        l24_rd16(rect, 6), x, y);
}

/* 2.2.4 aeed:1345: draws the dialog, opening it first when asked; all places, or only one (partial). points is
   ds:0x2ab7, the places' corners; medals ds:0x29e6, the four medal pictures. */
void w2d_drawStackGroupDialog(int16_t opening, int16_t partial, int16_t slot, const uint8_t *stack,
    const int16_t *count, const int16_t *points, const uint8_t *medals, const uint8_t *layout, const uint8_t *types,
    const uint8_t *game, const uint8_t *armies, uint8_t *line, uint8_t *bonus, uint8_t *text, uint32_t text_far)
{
    const uint8_t opened = (uint8_t)opening, one = (uint8_t)partial;
    if (opened) {
        W2D_CALL(w2d_l24_openDialog)(DIALOG, L24_FAR(0x44fe, 0xa2), L24_FAR(0x44fe, 0xa7), L24_FAR(0x44fe, 0x93),
            L24_FAR(0x44fe, 0x98), L24_FAR(0x44fe, 0x9d));
        snprintf((char *)line, 16, "(max +%d)", l24_rd16(game, L24_LIMIT));
        W2D_CALL(w2d_l24_setStrv)(LINE_LIMIT, L24_DATA(0x99ee));
    }
    W2D_CALL(w2d_l24_bonusBreakdown)(bonus);
    const int16_t last = one ? slot : L24_PLACES - 1;
    for (int16_t i = one ? slot : 0; i <= last; ++i) {
        const int16_t x = points[2 * i], y = points[2 * i + 1], side = l24_rd16(game, L24_SIDE);
        if (i >= *count) {
            W2D_CALL(w2d_l24_drawArmy)(-1, side, 0, x, y, 0, 0, 0, 0, 1, 0, 0);
            continue;
        }
        const uint8_t *army = l24_place(armies, stack, i);
        const int16_t picture = l24_armyPicture(army, game), kind = (int8_t)army[L24_ARMY_TYPE];
        const uint8_t *type = types + L24_TYPE_SIZE * kind, mark = stack[L24_MARK + i];
        W2D_CALL(w2d_l24_transScreen)(L24_PICTURE_PARTS, (int16_t)((l24_groupColor(stack, game, i) - 1) * 32 + 0xb7), 0,
            0x20, 0x1e, x, y);
        if (l24_rd16(army, L24_ARMY_FLAGS) & L24_FLAG_SHIP)
            W2D_CALL(w2d_l24_transScreen)(L24_PICTURE_BADGES, 0x1b8, 0x1f, 0x1b, 9, (int16_t)(x + 2),
                (int16_t)(y + 0x13));
        W2D_CALL(w2d_l24_transScreen)((int16_t)(mark ? side + L24_PICTURE_SIDE : L24_PICTURE_GREY),
            (int16_t)(picture % 16 * 32), (int16_t)(picture / 16 * 30), 0x20, 0x1d, x, y);
        if (!opened)
            W2D_CALL(w2d_l24_paintRect)((int16_t)(x + 0x20), y, (int16_t)(x + 0x30), (int16_t)(y + 0x1d));
        if (kind != L24_TYPE_HERO && type[L24_TYPE_PLAIN] == 0) {
            for (int16_t k = 0; k < (int8_t)army[L24_ARMY_RANK]; ++k)
                draw_rect(L24_PICTURE_PARTS, medals + 8 * k, (int16_t)(x + k / 2 * 8 + 0x20),
                    (int16_t)(y + k % 2 * 9 + 8));
        }
        W2D_CALL(w2d_l24_setStrv)((int16_t)(LINE_NAME + i), kind == L24_TYPE_HERO
            ? L24_FAR(0x3ba8, (int8_t)army[L24_ARMY_RANK] * 20 + HERO_NAMES) : W2D_CALL(w2d_l24_typeName)(kind));
        int16_t strength = (int8_t)army[L24_ARMY_STRENGTH];
        if (kind == L24_TYPE_HERO)
            strength = (int16_t)(strength + W2D_CALL(w2d_l24_itemStrength)(army));
        snprintf((char *)text, 10, "%d", strength > STRENGTH_MAX ? STRENGTH_MAX : strength);
        W2D_CALL(w2d_l24_setStrv)((int16_t)(LINE_STRENGTH + i), text_far);
        if (mark)
            snprintf((char *)text, 10, "(%d)", l24_rd16(bonus, 2 * i));
        W2D_CALL(w2d_l24_setStrv)((int16_t)(LINE_BONUS + i), mark ? text_far : L24_DATA(0x2bb1));
        snprintf((char *)text, 10, "%d", (int8_t)army[L24_ARMY_MOVES]);
        W2D_CALL(w2d_l24_setStrv)((int16_t)(LINE_MOVES + i), text_far);
        const int16_t badge = travel_badge(army, type);
        if (badge)
            draw_rect(L24_PICTURE_BADGES, layout + badge, (int16_t)(x + 0x100), (int16_t)(y + 8));
        W2D_CALL(w2d_l24_setStrv)((int16_t)(LINE_SPECIAL + i),
            W2D_CALL(w2d_l24_bonusLine)(kind, l24_rd32(stack, L24_ARMY + 4 * i)));
    }
}

/* 2.2.4 aeed:0faa: help on a place of the panel: the army there, or one of the side's four totals. */
void w2d_handleStackPanelClick(int16_t x, int16_t y, int16_t place, const int16_t *economy, const int16_t *count,
    const uint8_t *stack, const uint8_t *totals, const uint8_t *game, const uint8_t *armies, uint8_t *text,
    uint32_t text_far)
{
    static const char *const formats[4] = {
        "You have %d cities!", "You have %d gold!", "You earn %d gold!", "You pay %d gold!"
    };
    static const uint16_t titles[4] = { 0x2b33, 0x2b56, 0x2b76, 0x2b93 };
    if (*economy == 0 && place < *count) {
        const uint8_t *army = l24_place(armies, stack, place);
        W2D_CALL(w2d_l24_popupBody)(l24_armyPicture(army, game), (int8_t)army[L24_ARMY_SIDE],
            (int8_t)army[L24_ARMY_STRENGTH], (int8_t)army[L24_ARMY_ID], (int8_t)army[L24_ARMY_MOVES],
            (int8_t)army[L24_ARMY_RANK], x, y);
        return;
    }
    W2D_CALL(w2d_l24_popupBox)(x, y, 0);
    if (*economy == 0) {
        W2D_CALL(w2d_l24_twoLines)(L24_DATA(0x2af8), L24_DATA(0x2b04));
        return;
    }
    if ((uint16_t)place > 3)
        return;
    const int16_t side = l24_rd16(game, L24_SIDE);
    const int16_t value = place == 1 ? l24_rd16(game, (uint16_t)(side * 20) + L24_GOLD)
        : l24_rd16(totals, 2 * side + (place == 0 ? 0x20 : place == 3 ? 0x10 : 0));
    snprintf((char *)text, 50, formats[place], value);
    W2D_CALL(w2d_l24_twoLines)(L24_DATA(titles[place]), text_far);
}
