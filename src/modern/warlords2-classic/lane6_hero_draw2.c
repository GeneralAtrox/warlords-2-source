#include "lane6_hero_draw2.h"
#include "lane6_hd_local.h"
#include "lane6_hero_items.h"

/* The hero dialog itself (6c1b:00f9, WARLORD2.EXE 1.02). W3 0.10b: War3/Herolst.cpp. */

enum { SCN_SIDE = 0x110, SCN_HERO_NAMES = 0x223, SCN_HERO_LEVELS = 0x5e3, SCN_ITEMS = 0xce9, SCN_CITY_NAMES = 0x1581,
    CITY_BYTES = 65 };
#define SCREEN L6_DS(0x342a)

static void draw_frame(uint8_t *menu_locked)
{
    if (l6_word(menu_locked, 0)) {
        W2C_CALL(w2c_l6RestoreArea)(0, 0, 0x100, 0x91);
        W2C_CALL(w2c_l6RestoreArea)(0, 0x11e, 0x48, 0x15);
        return;
    }
    l6_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l6DialogOpen)(2);
    W2C_CALL(w2c_l6Pen)(0);
    uint64_t area = hd_rect(0x134, 0xce, 0xf8, 0x81);
    W2C_CALL(w2c_l6Frame)(&area);
    area = hd_rect(0x133, 0xcd, 0xfa, 0x83);
    W2C_CALL(w2c_l6Box)(&area, 4, 2);
}

/* The stack row: the hero, the other armies, then empty places up to eight. */
static void draw_stack(int16_t count, uint32_t hero, int16_t side, const uint8_t *stack, const uint8_t *armies)
{
    int16_t at = 1;
    W2C_CALL(w2c_l6ArmySprite)(HD_HERO_TYPE, side, SCREEN, 0x130, 0x6e, 0, 0, 0, 0, 1, 0, 0);
    for (int16_t i = 0; i < count; ++i) {
        uint32_t far = l6_long(stack, 4 * i);
        if (far == hero) continue;
        int16_t type = (int8_t)hd_far_army(armies, far)[HD_ARMY_TYPE];
        W2C_CALL(w2c_l6ArmySprite)(type, side, SCREEN, (int16_t)(0x130 + 32 * at), 0x6e, 0, 0, 0, 0, 1, 0, 0);
        ++at;
    }
    for (; at < 8; ++at) W2C_CALL(w2c_l6ArmySprite)(-1, side, SCREEN, (int16_t)(0x130 + 32 * at), 0x6e, 0, 0, 0, 0, 1, 0, 0);
}

static void draw_labels(int16_t city, const uint8_t *hero, uint8_t *work)
{
    static const int16_t place[5][2] = { { 0x180, 0x91 }, { 0x180, 0xa5 }, { 0x180, 0xb9 }, { 0x210, 0xa5 },
        { 0x210, 0xb9 } };
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    for (int16_t i = 0; i < 5; ++i) {
        uint32_t label = W2C_CALL(w2c_l6Text)(0x83, (int16_t)(i ? i + 1 : city >= 0));
        W2C_CALL(w2c_l6TextRight)(place[i][0], place[i][1], label);
    }
    W2C_CALL(w2c_l6FormatTurnWord)(work, W2C_CALL(w2c_l6Text)(0x83, 6), (int16_t)(l6_word(hero, L6_HERO_INDEX) + 1),
        l6_word(hero, L6_HERO_COUNT));
    W2C_CALL(w2c_l6TextAtOwn)(0x138, 0x15b, work);
}

static void show_number(int16_t x, int16_t y, uint16_t format, int16_t value, uint8_t *work)
{
    W2C_CALL(w2c_l6FormatWord)(work, L6_DS(format), value);
    W2C_CALL(w2c_l6TextAtOwn)(x, y, work);
}

/* The nearest city, the battle bonus, the strength with its command bonus, the level and its experience. */
static void draw_statistics(int16_t nearest, const uint8_t *army, uint32_t far, const uint8_t *bonus,
    const uint8_t *scenario, uint8_t *work)
{
    int16_t level = (int16_t)((int8_t)army[HD_ARMY_LEVEL] + W2C_CALL(w2c_l6HdBattle)(far));
    if (level > 9) level = 9;
    int16_t strength = (int16_t)(l6_word(bonus, 2 * level) + W2C_CALL(w2c_l6HdCommand)(far));
    W2C_CALL(w2c_l6TextAt)(0x188, 0x91, L6_SCENARIO(SCN_CITY_NAMES + CITY_BYTES * nearest));
    show_number(0x188, 0xa5, 0xd6e, W2C_CALL(w2c_l6HdBattle)(far), work);
    show_number(0x188, 0xb9, 0xd72, strength, work);
    uint8_t experience = scenario[SCN_HERO_LEVELS + (int8_t)army[HD_ARMY_HERO]];
    show_number(0x218, 0xa5, 0xd76, (int16_t)((experience & 3) + 1), work);
    show_number(0x218, 0xb9, 0xd79, (int16_t)(experience >> 2 & 0x3f), work);
}

/* The carried items fill the picker; the window starts at the first. */
static void start_items(uint8_t *hero, uint8_t *window, const uint8_t *picker, const uint8_t *scenario)
{
    int16_t count = l6_word(picker, L6_PICK_COUNT);
    const uint8_t *first = scenario + SCN_ITEMS + L6_ITEM_BYTES * l6_word(picker, L6_PICK_LIST);
    l6_put(hero, L6_HERO_MODE, count != 0 && first[L6_ITEM_PLACE] == 1);
    l6_put(window, L6_WINDOW_ABOVE, -1);
    l6_put(window, L6_WINDOW_AT, count > 0 ? 0 : -1);
    l6_put(window, L6_WINDOW_BELOW, count > 1 ? 1 : -1);
}

void w2c_drawHeroInspectDialog(uint8_t *hero, uint8_t *window, uint8_t *menu_locked, const uint8_t *heroes,
    const uint8_t *stack, const uint8_t *picker, const uint8_t *bonus, const uint8_t *scenario, const uint8_t *armies,
    uint8_t *work)
{
    W2C_CALL(w2c_l6MouseHide)();
    int16_t index = hd_shown_army(hero, heroes), count; /* armiesAtTile always sets it */
    const uint8_t *army = armies + L6_ARMY_BYTES * index;
    uint32_t far = hd_army_far(index);
    int16_t x = l6_word(army, HD_ARMY_X), y = l6_word(army, HD_ARMY_Y);
    W2C_CALL(w2c_l6HdArmiesAt)(x, y, &count);
    int16_t city = W2C_CALL(w2c_l6HdCityAt)(x, y);
    int16_t nearest = W2C_CALL(w2c_l6HdNearestCity)(x, y, 0xe, 1);
    draw_frame(menu_locked);
    W2C_CALL(w2c_l6Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l6TextCentred)(0x1b0, 0x3e, L6_SCENARIO(SCN_HERO_NAMES + 20 * (int8_t)army[HD_ARMY_HERO]));
    draw_stack(count, far, l6_word(scenario, SCN_SIDE), stack, armies);
    draw_labels(city, hero, work);
    draw_statistics(nearest, army, far, bonus, scenario, work);
    W2C_CALL(w2c_l6HdInventory)(6, 0, 0, far);
    start_items(hero, window, picker, scenario);
    W2C_CALL(w2c_l6HeroItemRows)();
    W2C_CALL(w2c_l6MouseShow)();
    W2C_CALL(w2c_l6HdUiReset)();
    memset(work, 0, HD_WORK_BYTES);
}
