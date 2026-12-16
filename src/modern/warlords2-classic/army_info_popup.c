#include "army_info_popup.h"
#include "lane7_calls.h"
#include "popup_box.h"
#include <string.h>

enum { PICTURE = 0x28, HERO_TYPE = 28, HERO_NAMES = 0x223, ABILITY_BYTES = 6, MEDALS = 4, BOX_BYTES = 8, LINE = 8 };
#define ICONS 0x312557e2u
/* ds: "Strength: %d" and so on, one set for each popup */
enum { TYPE_STRENGTH = 0x107c, TYPE_MOVES = 0x1089, TYPE_TIME = 0x1096, TYPE_COST = 0x109f, LIVE_STRENGTH = 0x10a8,
    LIVE_MOVES = 0x10b5, LIVE_REMAINING = 0x10c2, LIVE_UPKEEP = 0x10cd };

static int open_popup(int16_t x, int16_t y, uint8_t *popup, const uint8_t *layout, uint8_t *work)
{
    W2C_CALL(w2c_l7ClampPopup)(work, x, y);
    if (!w2c_popupCover(popup, work)) return 0;
    w2c_popupBackground(popup, layout + POPUP_LARGE, PICTURE);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    return 1;
}

static void draw_army(int16_t type, uint32_t name, const uint8_t *popup, const uint8_t *scenario)
{
    int16_t x = l4_word(popup, POPUP_AT_X), y = l4_word(popup, POPUP_AT_Y);
    W2C_CALL(w2c_l4TextCentred)(x + 0x70, y + 8, name);
    W2C_CALL(w2c_l4ArmySprite)(type, l4_word(scenario, SCN_SIDE), L4_SCREEN, x + 0x60, y + 0x1f, 0, 0, 0, 0, 1, 0, 0);
}

/* A number with its name, to the left or the right of the middle. */
static void number(const uint8_t *popup, int right, int16_t down, int format, int16_t value, uint8_t *line)
{
    int16_t x = l4_word(popup, POPUP_AT_X), y = (int16_t)(l4_word(popup, POPUP_AT_Y) + down);
    W2C_CALL(w2c_l4FormatCount)(line, 0x31250000u | (uint32_t)format, value);
    if (right) W2C_CALL(w2c_l4TextAtOwn)(x + 0x78, y, line);
    else W2C_CALL(w2c_l4TextRightOwn)(x + 0x68, y, line);
}

static void copy_icon(const uint8_t *popup, int16_t from_x, int16_t from_y, int16_t width, int16_t height, int16_t right,
    int16_t down)
{
    W2C_CALL(w2c_l4CopyRect)(ICONS, from_x, from_y, width, height, L4_SCREEN, l4_word(popup, POPUP_AT_X) + right,
        l4_word(popup, POPUP_AT_Y) + down);
}

/* How the army moves: it flies, or goes through woods, over hills, or both. */
static void draw_ability(const uint8_t *popup, const uint8_t *ability)
{
    int16_t from_x = ability[0] ? 0xb8 : ability[1] && ability[2] ? 0xd8 : ability[1] ? 0xf8 : ability[2] ? 0x98 : 0;
    if (from_x) copy_icon(popup, from_x, 0x1e, 0x20, 10, 0x60, 0x67);
}

void w2c_drawArmyTypePopupBody(int16_t type, int16_t time, int16_t strength, int16_t cost, int16_t moves, int16_t x,
    int16_t y, uint8_t *popup, const uint8_t *layout, const uint8_t *abilities, const uint8_t *scenario, uint8_t *work)
{
    if (open_popup(x, y, popup, layout, work)) {
        draw_army(type, W2C_CALL(w2c_l4ArmyName)(type), popup, scenario);
        number(popup, 0, 0x42, TYPE_STRENGTH, strength, work + LINE);
        number(popup, 1, 0x42, TYPE_MOVES, moves, work + LINE);
        number(popup, 0, 0x56, TYPE_TIME, time, work + LINE);
        number(popup, 1, 0x56, TYPE_COST, cost, work + LINE);
        draw_ability(popup, abilities + ABILITY_BYTES * type);
    }
    memset(work, 0, 0x3a);
}

static void draw_medals(int16_t medals, const uint8_t *popup, const uint8_t *pictures)
{
    for (int i = 0; i < MEDALS && i < medals; ++i) {
        const uint8_t *from = pictures + 8 * i;
        copy_icon(popup, l4_word(from, 0), l4_word(from, 2), l4_word(from, 4), l4_word(from, 6), i & 1 ? 0x58 : 0x80,
            i & 2 ? 0x2d : 0x24);
    }
}

void w2c_drawLiveArmyPopupBody(int16_t type, int16_t moves, int16_t strength, int16_t upkeep, int16_t remaining,
    int16_t medals, int16_t x, int16_t y, uint8_t *popup, const uint8_t *layout, const uint8_t *abilities,
    const uint8_t *medal_pictures, const uint8_t *scenario, uint8_t *work)
{
    int hero = type == HERO_TYPE;
    if (type != -1 && open_popup(x, y, popup, layout, work)) {
        uint32_t name = hero ? L4_SCENARIO + HERO_NAMES + (uint32_t)(20 * medals) : W2C_CALL(w2c_l4ArmyName)(type);
        draw_army(type, name, popup, scenario);
        if (!hero) draw_medals(medals, popup, medal_pictures);
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        number(popup, 0, 0x42, LIVE_STRENGTH, strength, work + LINE);
        number(popup, 1, 0x42, LIVE_MOVES, moves, work + LINE);
        number(popup, 0, 0x56, LIVE_REMAINING, remaining, work + LINE);
        number(popup, 1, 0x56, LIVE_UPKEEP, upkeep, work + LINE);
        draw_ability(popup, abilities + ABILITY_BYTES * type);
    }
    memset(work, 0, 0x3c);
}
