#include <stdio.h>
#include <string.h>

#include "dlane3_calls.h"
#include "dlane3_info.h"
#include "dlane3_popup.h"

enum { TEXT = 64, CITY = 0x157d, CITY_SIZE = 65, SITE = 0x811, SITE_SIZE = 31, MARKS = 0x6f, ON_MAP = 1 };

/* A dialog line "Label: value". */
static void say_number(uint8_t *work, int16_t line, const char *format, int16_t value)
{
    snprintf((char *)work, TEXT, format, value);
    W2D_CALL(w2d_l3_setTextOwn)(line, work);
}

/* One small picture: where it is on its sheet, as four words, and where it goes. */
static void draw_mark(int16_t sheet, const uint8_t *rect, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l3_sprite)(sheet, l3_word(rect, 0), l3_word(rect, 2), l3_word(rect, 4), l3_word(rect, 6), x, y);
}

/* The picture for what an army type can do: the first ability wins, and the other two have one for both. */
void w2d_drawArmyAbility(const uint8_t *abilities, const uint8_t *rects, int16_t type, int16_t x, int16_t y)
{
    const uint8_t *can = abilities + 6 * type;
    int which;
    if (can[0]) which = 0;
    else if (can[1]) which = can[2] ? 3 : 2;
    else if (can[2]) which = 1;
    else return;
    draw_mark(0x8d, rects + 8 * which, x, y);
}

void w2d_drawArmyTypePopupBody(int16_t type, int16_t time, int16_t strength, int16_t cost, int16_t moves, int16_t x,
    int16_t y, uint8_t *popup, const uint8_t *view, const uint8_t *side, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *work)
{
    uint8_t box[8];
    w2d_measureArmyPopupBox(box, x, y, view);
    w2d_openPopupBox(popup, 0x20, box);
    W2D_CALL(w2d_l3_setText)(3, W2D_CALL(w2d_l3_typeName)(type));
    W2D_CALL(w2d_l3_army)(type, l3_word(side, 0), 0, 96, 31, 0, 0, 0, 0, 1, 0, 0);
    say_number(work, 4, "Strength: %d", strength);
    say_number(work, 5, "Movement: %d", moves);
    say_number(work, 6, "Time: %d", time);
    say_number(work, 7, "Cost: %d", cost);
    memset(work, 0, TEXT);
    W2D_CALL(w2d_l3_refresh)();
    w2d_drawArmyAbility(abilities, ability_rects, type, 96, 103);
}

void w2d_drawLiveArmyPopupBody(int16_t type, int16_t moves, int16_t strength, int16_t upkeep, int16_t remain,
    int16_t number, int16_t x, int16_t y, uint8_t *popup, const uint8_t *view, const uint8_t *side,
    const uint8_t *abilities, const uint8_t *ability_rects, const uint8_t *group_rects, uint8_t *work)
{
    static const int16_t mark_at[4][2] = {{128, 37}, {88, 38}, {128, 47}, {88, 47}};
    uint8_t box[8];
    int hero = type == 0x1c || type == 0x1d;
    if (type == -1) return;
    w2d_measureArmyPopupBox(box, x, y, view);
    w2d_openPopupBox(popup, 0x20, box);
    W2D_CALL(w2d_l3_setText)(3, hero ? L3_STATE(0x223 + 20 * number) : W2D_CALL(w2d_l3_typeName)(type));
    W2D_CALL(w2d_l3_army)(type, l3_word(side, 0), 0, 96, 33, 0, 0, 0, 0, 1, 0, 0);
    for (int k = 0; !hero && k < 4 && k < number; k++)
        draw_mark(MARKS, group_rects + 8 * k, mark_at[k][0], mark_at[k][1]);
    say_number(work, 4, "Strength: %d", strength);
    say_number(work, 5, "Movement: %d", moves);
    say_number(work, 6, "Remain: %d", remain);
    say_number(work, 7, "Upkeep: %d", upkeep);
    memset(work, 0, TEXT);
    W2D_CALL(w2d_l3_refresh)();
    w2d_drawArmyAbility(abilities, ability_rects, type, 96, 103);
}

void w2d_openSignpostPopup(int16_t x, int16_t y, uint8_t *popup, const uint8_t *state, const uint8_t *view,
    uint8_t *text)
{
    uint8_t box[8], inside[8], room[8];
    w2d_measureFloatingPopupBox(box, inside, room, x, y, ON_MAP, state, view);
    w2d_openPopupBox(popup, 0x1f, box);
    W2D_CALL(w2d_l3_signText)(x, y, text, text + 50);
    W2D_CALL(w2d_l3_setTextOwn)(1, text);
    W2D_CALL(w2d_l3_setTextOwn)(2, text + 50);
    memset(text, 0, 100);
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_openTileStackPopup(int16_t x, int16_t y, const uint8_t *popup, const uint8_t *list, const uint8_t *armies,
    const uint8_t *state)
{
    int16_t count;
    W2D_CALL(w2d_l3_collectArmies)(x, y, &count);
    if (count == 0) return;
    W2D_CALL(w2d_l3_sortArmies)(count, 0);
    int16_t down = (int16_t)(l3_word(popup, 4) + 16);
    int16_t across = (int16_t)(l3_word(popup, 2) + l3_word(popup, 6) / 2 - count * 28 / 2 - 8);
    for (int k = 0; k < count; k++, across = (int16_t)(across + 28)) {
        const uint8_t *army = armies + (uint16_t)(l3_word(list, 4 * k) - 0x8880);
        int16_t type = (int8_t)army[4];
        if (type == 0x1c && l3_word(state, 0x593 + 2 * (int8_t)army[10]) == 1) type++;
        W2D_CALL(w2d_l3_army)(type, (int8_t)army[5], 0, across, down, 0, 0, (int8_t)army[7], (int8_t)army[8], 0, 0, 0);
    }
}

/* Where a side's shield goes in the popup: so far from its left side. */
static void draw_shield(const uint8_t *popup, int16_t side, int16_t size, int x, int y)
{
    W2D_CALL(w2d_l3_shield)(side, size, 0, (int16_t)(l3_word(popup, 2) + x), (int16_t)(l3_word(popup, 4) + y));
}

static void draw_number(uint8_t *work, int16_t x, int16_t value)
{
    snprintf((char *)work, TEXT, "%d", value);
    W2D_CALL(w2d_l3_textAtOwn)(3, x, 33, work, 0x7f, 0x23, 0x28, 0x20, 0);
}

void w2d_drawCityTilePopup(int16_t city, const uint8_t *popup, const uint8_t *state, const uint8_t *tiles,
    uint8_t *work)
{
    const uint8_t *at = state + CITY + CITY_SIZE * city;
    int16_t x = l3_word(at, 0), y = l3_word(at, 2), owner = (int8_t)at[21], width = l3_word(popup, 6);
    int standing = state[0x710 + tiles[224 * y + 2 * x]] == 10;
    W2D_CALL(w2d_l3_setText)(1, L3_STATE(CITY + 4 + CITY_SIZE * city));
    if (standing) {
        if (owner < 8) {
            draw_shield(popup, owner, 2, 24, 10);
            draw_shield(popup, owner, 2, width - 48, 10);
        }
        W2D_CALL(w2d_l3_sprite)(0x6f, 0x264, 0, 24, 11, 48, 36);
        draw_number(work, 80, l3_word(at, 42));
        W2D_CALL(w2d_l3_sprite)(0x6b, 0x25b, 0x40, 15, 11, 0x94, 36);
        draw_number(work, 0xb4, (int8_t)at[20]);
        memset(work, 0, TEXT);
    } else {
        W2D_CALL(w2d_l3_setText)(2, L3_DS(0xae4));  /* Razed! */
    }
    for (int16_t side = 0; side < 8; side++) {
        const uint8_t *capital = state + 0x193 + 20 * side;
        if (l3_word(capital, 0) != x || l3_word(capital, 2) != y) continue;
        if (standing) {
            draw_shield(popup, side, 6, width / 2 - 24, 44);
        } else {
            draw_shield(popup, side, 6, 16, 10);
            draw_shield(popup, side, 6, width - 56, 10);
        }
        break;
    }
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_drawSiteTilePopup(int16_t site, const uint8_t *state, const uint8_t *tiles)
{
    const uint8_t *at = state + SITE + SITE_SIZE * site;
    uint16_t line = 0xaf1;  /* Blessings & Quests! */
    W2D_CALL(w2d_l3_setText)(1, L3_STATE(SITE + 4 + SITE_SIZE * site));
    if (at[24] != 1)
        line = tiles[224 * l3_word(at, 2) + 2 * l3_word(at, 0) + 1] & 0x40 ? 0xb11 : 0xb05;  /* Explored!, Unexplored! */
    W2D_CALL(w2d_l3_setText)(2, L3_DS(line));
    W2D_CALL(w2d_l3_refresh)();
}
