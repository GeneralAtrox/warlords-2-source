#include <stdio.h>

#include "dlane24_stack.h"

/* The panel below the map in Deluxe 2.2.4 (segment aeed): the armies of the selected group's square with their
   groups and moves, or the side's cities, gold, income and upkeep when nothing is selected. It is drawn into
   picture 2 and then copied to the screen, unless a dialog is open. */

enum { PICTURE_BACK = 1, PICTURE_SAVED = 8, PICTURE_BUTTONS = 0x6b, HANDLE = 0x1e, STRIDE = 0x18 };
enum { FONT_SMALL = 3, TEXT_W = 0x28, TEXT_H = 0x20, INK_GOLD = 0x23, INK_WHITE = 0x7f };
enum { DIGIT_X = 0xf7, DIGIT_Y = 0x1f, DIGIT_SIZE = 7, DIGIT_STEP = 8 };
enum { UPKEEP_OF = 0x8264 - 0x8254, CITIES_OF = 0x8274 - 0x8254 };

static int16_t side_of(const uint8_t *game)
{
    return l24_rd16(game, L24_SIDE);
}

/* Draws a part of a picture into the panel; x and y are screen places. */
static void draw_part(int16_t picture, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l24_trans)(picture, sx, sy, w, h, L24_PANEL, (int16_t)(x - L24_PANEL_X), (int16_t)(y - L24_PANEL_Y));
}

static void draw_layout(int16_t picture, const uint8_t *layout, int16_t source, int16_t place)
{
    draw_part(picture, l24_rd16(layout, source), l24_rd16(layout, source + 2), l24_rd16(layout, source + 4),
        l24_rd16(layout, source + 6), l24_rd16(layout, place), l24_rd16(layout, place + 2));
}

static void draw_digit(char digit, int16_t x, int16_t y)
{
    draw_part(L24_PICTURE_PARTS, (int16_t)((digit - '0') * 8 + DIGIT_X), DIGIT_Y, DIGIT_SIZE, DIGIT_SIZE, x, y);
}

static void show_panel(const int16_t *quiet)
{
    if (*quiet == 0)
        W2D_CALL(w2d_l24_blitScreen)(L24_PANEL, 0, 0, L24_PANEL_W, L24_PANEL_H, L24_PANEL_X, L24_PANEL_Y);
}

/* 2.2.4 aeed:03eb: puts the panel's background in picture 2. The first time (dirty) it is read from the screen. */
void w2d_clearInfoArea(uint8_t *dirty, uint8_t *back, uint8_t *panel)
{
    if (*dirty) {
        W2D_CALL(w2d_l24_blitScreen)(PICTURE_SAVED, 0xf, 2, L24_PANEL_W, L24_PANEL_H, L24_PANEL_X, L24_PANEL_Y);
        W2D_CALL(w2d_l24_blitFromScreen)(PICTURE_BACK, L24_PANEL_X, L24_PANEL_Y, L24_PANEL_W, L24_PANEL_H, 0, 0);
        *dirty = 0;
    }
    W2D_CALL(w2d_l24_pictureInfo)(PICTURE_BACK, back);
    W2D_CALL(w2d_l24_pictureInfo)(L24_PANEL, panel);
    W2D_CALL(w2d_l24_mapPair)(l24_rd16(back, HANDLE), l24_rd16(panel, HANDLE));
    const uint32_t from = W2D_CALL(w2d_l24_firstBits)(l24_rd16(back, HANDLE));
    const uint32_t to = W2D_CALL(w2d_l24_secondBits)(l24_rd16(panel, HANDLE));
    W2D_CALL(w2d_l24_copyRect)(from, 0, 0, L24_PANEL_W, L24_PANEL_H, to, 0, 0, l24_rd16(back, STRIDE),
        l24_rd16(panel, STRIDE));
}

/* 2.2.4 aeed:04a0: one army of the panel, in its group's frame; grey when it is not in the selected group.
   picture -1 is an empty place. */
void w2d_drawInfoAreaArmy(int16_t picture, int16_t x, int16_t y, int16_t color, int16_t grey, int16_t ship,
    const uint8_t *game)
{
    const int16_t sheet = (int16_t)(grey ? L24_PICTURE_GREY : side_of(game) + L24_PICTURE_SIDE);
    draw_part(L24_PICTURE_PARTS, (int16_t)(picture == -1 ? 0x1d7 : (color - 1) * 32 + 0xb7), 0, 0x20, 0x1e, x, y);
    if (picture == -1)
        return;
    if ((uint8_t)ship)
        draw_part(L24_PICTURE_BADGES, 0x1b8, 0x1f, 0x1b, 9, (int16_t)(x + 2), (int16_t)(y + 0x13));
    draw_part(sheet, (int16_t)(picture % 16 * 32), (int16_t)(picture / 16 * 30), 0x20, 0x1d, x, y);
}

/* 2.2.4 aeed:057b: the brackets below the armies that start a group. */
void w2d_drawInfoAreaBrackets(const uint32_t *selected, const int16_t *count, const uint8_t *stack)
{
    for (int16_t i = 0; i < L24_PLACES; ++i) {
        if (*selected == 0 || i >= *count || l24_rd16(stack, L24_BRACKET + 2 * i) == L24_BRACKET_NONE)
            continue;
        W2D_CALL(w2d_l24_blit)(PICTURE_BUTTONS, 0x25b, l24_rd16(stack, L24_BRACKET + 2 * i) ? 0x10 : 0, 0x15, 0x10,
            L24_PANEL, (int16_t)(i * 40 + 0x10), 0x2f);
    }
}

/* 2.2.4 aeed:05e3: the panel's button: join all armies here, or split them when all are selected. */
void w2d_drawInfoAreaGroupButton(const uint32_t *selected, const int16_t *count, const uint8_t *game)
{
    if (l24_rd16(game, 0xd0 + 2 * side_of(game)) || *count < 2 || *selected == 0)
        return;
    const int16_t from = W2D_CALL(w2d_l24_allSelected)() ? 0x23f : 0x223;
    W2D_CALL(w2d_l24_blit)(PICTURE_BUTTONS, from, 0, 0x1c, 0x13, L24_PANEL, 0x149, 0x2d);
}

/* 2.2.4 aeed:08bb: whether every army of the stack is selected. */
uint8_t w2d_stackAllSelected(const uint32_t *selected, const int16_t *count, const uint8_t *stack)
{
    if (*selected == 0)
        return 0;
    if (*count == 1)
        return 1;
    for (int16_t i = 0; i < *count; ++i) {
        if (stack[L24_MARK + i] == 0)
            return 0;
    }
    return 1;
}

/* 2.2.4 aeed:064b: draws the panel. While the side's turn is hidden it shows the side's name only, in its colour
   (colors is ds:0x0096). */
void w2d_drawStackInfoPanel(const uint8_t *shown, const uint32_t *selected, int16_t *economy, const uint8_t *several,
    int16_t *group_size, uint32_t *group, const int16_t *count, const uint8_t *stack, const uint8_t *layout,
    const int16_t *quiet, const uint8_t *colors, const uint8_t *game, const uint8_t *armies)
{
    if (*shown == 0) {
        W2D_CALL(w2d_l24_clearInfoArea)();
        const int8_t color = (int8_t)colors[l24_rd16(game, 0xa0 + 2 * side_of(game))];
        W2D_CALL(w2d_l24_bitmapText)(L24_PANEL, FONT_SMALL, 0xb5, 0x12, game + (uint16_t)(side_of(game) * 20), color,
            INK_GOLD, TEXT_W, TEXT_H, 1);
        show_panel(quiet);
        return;
    }
    if (*selected == 0) {
        W2D_CALL(w2d_l24_drawEconomy)();
        return;
    }
    const uint8_t *leader = l24_army(armies, *selected);
    int16_t found;
    W2D_CALL(w2d_l24_collectArmies)(l24_rd16(leader, 0), l24_rd16(leader, 2), &found);
    W2D_CALL(w2d_l24_sortGroup)(found, 0);
    W2D_CALL(w2d_l24_clearInfoArea)();
    *economy = 0;
    if (*several == 0) {
        *group_size = 1;
        *group = *selected;
    }
    for (int16_t i = 0; i < L24_PLACES; ++i) {
        int16_t x = l24_rd16(layout, L24_SLOT + 4 * i);
        const int16_t y = l24_rd16(layout, L24_SLOT + 4 * i + 2);
        if (i >= *count) {
            W2D_CALL(w2d_l24_drawInfoAreaArmy)(-1, x, y, 1, 0, 0);
            continue;
        }
        const uint8_t *army = l24_place(armies, stack, i);
        W2D_CALL(w2d_l24_drawInfoAreaArmy)(l24_armyPicture(army, game), x, y, l24_groupColor(stack, game, i),
            stack[L24_MARK + i] == 0, (l24_rd16(army, L24_ARMY_FLAGS) & L24_FLAG_SHIP) != 0);
        char moves[8];
        snprintf(moves, sizeof moves, "%02d", (int8_t)army[L24_ARMY_MOVES]);
        x = (int16_t)(x + DIGIT_STEP);
        for (const char *digit = moves; *digit; ++digit) {
            draw_digit(*digit, x, (int16_t)(y + DIGIT_Y));
            x = (int16_t)(x + DIGIT_STEP);
        }
    }
    W2D_CALL(w2d_l24_drawSummary)(0);
    W2D_CALL(w2d_l24_drawInfoAreaBrackets)();
    W2D_CALL(w2d_l24_drawInfoAreaGroupButton)();
    show_panel(quiet);
}

/* 2.2.4 aeed:08f8: the panel without a selected group: cities, gold, income and upkeep. totals is ds:0x8254:
   for each side its income, then its upkeep and the number of its cities. */
void w2d_drawSideEconomyPanel(int16_t *economy, const uint8_t *totals, const uint8_t *layout, const int16_t *quiet,
    const uint8_t *game, uint8_t *line)
{
    static const char *const formats[4] = { "%d", "%dgp", "%dgp", "%dgp" };
    *economy = 1;
    W2D_CALL(w2d_l24_clearInfoArea)();
    for (int16_t i = 0; i < 4; ++i) {
        const int16_t side = side_of(game);
        const int16_t place = L24_TEXT_PLACE + 4 * i;
        int16_t value = l24_rd16(totals, 2 * side + (i == 0 ? CITIES_OF : i == 3 ? UPKEEP_OF : 0));
        if (i == 1)
            value = l24_rd16(game, (uint16_t)(side * 20) + L24_GOLD);
        draw_layout(L24_PICTURE_PARTS, layout, L24_ICON + 8 * i, L24_ICON_PLACE + 4 * i);
        snprintf((char *)line, 10, formats[i], value);
        W2D_CALL(w2d_l24_bitmapText)(L24_PANEL, FONT_SMALL, (int16_t)(l24_rd16(layout, place) - L24_PANEL_X),
            (int16_t)(l24_rd16(layout, place + 2) - L24_PANEL_Y), line, INK_WHITE, INK_GOLD, TEXT_W, TEXT_H, 0);
    }
    show_panel(quiet);
}

/* 2.2.4 aeed:0b00: the selected group's moves and the badge of how it travels: it flies, sails, or crosses the
   first or second kind of rough ground (or both). redraw puts their background back first and shows the panel. */
void w2d_formatSelectedStackSummary(int16_t redraw, const int16_t *economy, const uint32_t *selected,
    const int16_t *count, const uint8_t *stack, const int16_t *moves, const uint8_t *types, const uint8_t *layout,
    const int16_t *quiet, const uint8_t *armies)
{
    uint8_t ashore = 0, first = 0, second = 0;
    char text[10];
    if (*economy)
        return;
    W2D_CALL(w2d_l24_groupMoves)(L24_DATA(0x9966), L24_DATA(0x9986), *count);
    snprintf(text, sizeof text, "%02d", *selected ? *moves : 0);
    draw_layout(L24_PICTURE_PARTS, layout, L24_MOVES_BOX, L24_MOVES_PLACE);
    draw_layout(L24_PICTURE_PARTS, layout, L24_BADGE_BOX, L24_BADGE_BOX_PLACE);
    if (redraw)
        W2D_CALL(w2d_l24_blit)(PICTURE_SAVED, 0x160, 0x24, 0x10, 8, L24_PANEL, 0x151, 0x22);
    for (int16_t i = 0; text[i]; ++i)
        draw_digit(text[i], l24_rd16(layout, L24_DIGIT_PLACE + 4 * i), l24_rd16(layout, L24_DIGIT_PLACE + 4 * i + 2));
    for (int16_t i = 0; i < *count; ++i) {
        if (stack[L24_MARK + i] == 0)
            continue;
        const uint8_t *army = l24_place(armies, stack, i);
        const uint8_t *type = types + L24_TYPE_SIZE * (int8_t)army[L24_ARMY_TYPE];
        first |= type[L24_TYPE_FIRST] != 0;
        second |= type[L24_TYPE_SECOND] != 0;
        if (!(l24_rd16(army, L24_ARMY_FLAGS) & L24_FLAG_SHIP))
            ashore = 1;
    }
    if (redraw)
        W2D_CALL(w2d_l24_blit)(PICTURE_SAVED, 0x158, 7, l24_rd16(layout, L24_BADGE_FLIES + 4),
            l24_rd16(layout, L24_BADGE_FLIES + 6), L24_PANEL, 0x149, 5);
    int16_t badge = 0;
    if (W2D_CALL(w2d_l24_groupFlies)(L24_DATA(0x9966), L24_DATA(0x9986), *count))
        badge = L24_BADGE_FLIES;
    else if (!ashore)
        badge = L24_BADGE_SHIP;
    else if (first)
        badge = second ? L24_BADGE_BOTH : L24_BADGE_FIRST;
    else if (second)
        badge = L24_BADGE_SECOND;
    if (badge)
        draw_layout(L24_PICTURE_BADGES, layout, badge, L24_BADGE_PLACE);
    if (redraw)
        show_panel(quiet);
}
