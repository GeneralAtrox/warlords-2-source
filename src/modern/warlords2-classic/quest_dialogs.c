#include "quest_dialogs.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

/* A side's quest, from 3c04:0x1103. */
enum { QUESTS = 0x1103, QUEST_BYTES = 12, GIVEN = 0, KIND = 2, HERO = 4, TARGET = 6, COUNT_A = 8, COUNT_B = 10 };
enum { KILL_HERO, FIND_ITEM, SLAY_TYPE, DESTROY_ARMIES, TAKE_CITY, RAZE_CITY, ROB };
enum { REWARD_ITEM, REWARD_SITE, REWARD_GOLD, REWARD_ALLIES, ALLY_ARMY = 0x13 };
enum { ARMIES_AT = 0x8880, ARMY_BYTES = 22, HERO_ARMY = 0x1c, HERO_NAMES = 0x223, ITEM_WHERE = 22, ITEM_HOLDER = 23,
    SITES = 0x811, SITE_BYTES = 31, SITE_KNOWN = 29, CITIES = 0x157d, CITY_BYTES = 65, HIDDEN_MAP = 0x124, SEEN = 0x20 };
enum { LEFT = 0x1b0, MIDDLE = 0x1b8, FIRST_LINE = 0xaf };
#define QUEST_TITLE 0x312500b4u   /* "Quest" */
#define TEXT_FORMAT 0x312500c5u   /* "%s" */
#define REWARD_TITLE 0x312500c8u  /* "Quest" */
#define GOLD_WORD 0x312500d9u     /* "gold" */

static const uint8_t *quest_of(const uint8_t *scenario)
{
    return scenario + QUESTS + QUEST_BYTES * l4_word(scenario, SCN_SIDE);
}

static const uint8_t *hero_of(const uint8_t *scenario, const uint8_t *armies)
{
    return armies + ARMY_BYTES * l4_word(quest_of(scenario), HERO);
}

/* The far address of a hero army's name. */
static uint32_t hero_name(const uint8_t *army)
{
    return L4_SCENARIO + HERO_NAMES + (uint32_t)(20 * (int8_t)army[10]);
}

static void centred(int16_t y, uint32_t text)
{
    W2C_CALL(w2c_l4TextCentred)(MIDDLE, y, text);
}

static void text_at(int16_t y, int16_t group, int16_t which)
{
    centred(y, W2C_CALL(w2c_l4Text)(group, which));
}

static void number_at(int16_t y, int16_t group, int16_t which, int16_t number, uint8_t *work)
{
    W2C_CALL(w2c_l4FormatCount)(work, W2C_CALL(w2c_l4Text)(group, which), number);
    W2C_CALL(w2c_l4TextCentredOwn)(MIDDLE, y, work);
}

static void name_at(int16_t y, int16_t group, int16_t which, uint32_t name, uint8_t *work)
{
    W2C_CALL(w2c_l4FormatOneFar)(work, W2C_CALL(w2c_l4Text)(group, which), name);
    W2C_CALL(w2c_l4TextCentredOwn)(MIDDLE, y, work);
}

void w2c_acceptTempleQuest(void)
{
    W2C_CALL(w2c_l4AssignQuest)(0);
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4ShowQuest)();
}

void w2c_acceptTempleBlessing(uint8_t **group)
{
    W2C_CALL(w2c_l4BlessArmies)(W2C_CALL(w2c_l4SiteAt)(l4_word(*group, 0), l4_word(*group, 2)));
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RunGame)(0, 0);
}

static void draw_scroll(const uint8_t *layout)
{
    W2C_CALL(w2c_l4Sprite)(0x2d, l4_word(layout, 0), l4_word(layout, 2), l4_word(layout, 4), l4_word(layout, 6),
        l4_word(layout, 8), l4_word(layout, 10));
}

static void show_hero(const uint8_t *hero)
{
    W2C_CALL(w2c_l4Figure)(l4_word(hero, 0), l4_word(hero, 2), 1);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
}

void w2c_openShowQuestDialog(uint8_t *menu_locked, const uint8_t *layout, const uint8_t *scenario, const uint8_t *armies)
{
    const uint8_t *hero = hero_of(scenario, armies);
    int going = l4_word(quest_of(scenario), GIVEN) && l4_word(hero, 0) >= 0 && l4_word(hero, 2) >= 0 && hero[4] == HERO_ARMY;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(2);
    if (going) draw_scroll(layout);
    else {
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(LEFT, 0x86, W2C_CALL(w2c_l4Text)(0x14, -1));
    }
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(LEFT, 0x3e, QUEST_TITLE);
    W2C_CALL(w2c_l4UseScreen)(16);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4SetLook)(0x14a, 1);
    W2C_CALL(w2c_l4DrawMap)(0, 0, 0, 0);
    if (going) {
        W2C_CALL(w2c_l4DrawQuest)();
        show_hero(hero);
    }
    W2C_CALL(w2c_l4MouseShow)();
}

/* "X's Quest" over a line. */
static void draw_heading(const uint8_t *hero, const uint8_t *scenario, uint8_t *work)
{
    W2C_CALL(w2c_l4Font)(2, 0, 7, 1);
    sprintf((char *)work, "%s's Quest", (const char *)scenario + HERO_NAMES + 20 * (int8_t)hero[10]);
    W2C_CALL(w2c_l4TextCentredOwn)(MIDDLE, 0x91, work);
    W2C_CALL(w2c_l4Pen)(0);
    W2C_CALL(w2c_l4Rule)(0x168, 0xa5, 0xa0);
}

/* The way to the target in words. */
static void draw_way(int16_t y, const uint8_t *hero, const uint8_t *target, const uint8_t *directions)
{
    int16_t way = W2C_CALL(w2c_l4Direction)(l4_word(hero, 0), l4_word(hero, 2), l4_word(target, 0), l4_word(target, 2));
    centred(y, l4_long(directions, 4 * way));
}

static void draw_line(const uint8_t *hero, const uint8_t *target)
{
    W2C_CALL(w2c_l4MapLine)(l4_word(hero, 0), l4_word(hero, 2), l4_word(target, 0), l4_word(target, 2), 8);
}

static void draw_kill_hero(int16_t target, const uint8_t *hero, const uint8_t *armies, const uint8_t *directions,
    uint8_t *work)
{
    const uint8_t *enemy = armies + ARMY_BYTES * target;
    uint32_t enemy_at = 0x1e1d0000u + ARMIES_AT + (uint32_t)(ARMY_BYTES * target);
    text_at(FIRST_LINE, 0x15, 0);
    text_at(FIRST_LINE + 20, 0x15, 1);
    name_at(FIRST_LINE + 40, 0x15, 2, L4_SCENARIO + (uint32_t)(SCN_NAME_BYTES * (int8_t)enemy[5]), work);
    centred(FIRST_LINE + 60, hero_name(enemy));
    text_at(FIRST_LINE + 90, 0x15, 3);
    draw_way(FIRST_LINE + 110, hero, enemy, directions);
    draw_line(hero, enemy);
    W2C_CALL(w2c_l4PointMarker)(enemy_at, 8);
    W2C_CALL(w2c_l4PointBox)(enemy_at, 8);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
}

/* The item lies in a site (2), or somewhere on the map (1), or an army has it (3). */
static void draw_find_item(int16_t target, const uint8_t *hero, uint8_t *scenario, const uint8_t *directions,
    uint8_t *work)
{
    const uint8_t *item = scenario + SCN_ITEMS + SCN_ITEM_BYTES * target;
    uint8_t *place = &work[80];
    text_at(FIRST_LINE, 0x16, 0);
    text_at(FIRST_LINE + 20, 0x16, 1);
    centred(FIRST_LINE + 40, L4_SCENARIO + SCN_ITEMS + (uint32_t)(SCN_ITEM_BYTES * target));
    text_at(FIRST_LINE + 70, 0x16, 2);
    W2C_CALL(w2c_l4OrderTarget)(target, place, place + 2);
    draw_way(FIRST_LINE + 90, hero, place, directions);
    if (item[ITEM_WHERE] == 2) {
        uint8_t *site = scenario + SITES + SITE_BYTES * l4_word(item, ITEM_HOLDER);
        l4_put(site, SITE_KNOWN, l4_word(site, SITE_KNOWN) | 1 << scenario[SCN_SIDE]);
    }
    if (item[ITEM_WHERE] >= 1 && item[ITEM_WHERE] <= 3) {
        draw_line(hero, place);
        W2C_CALL(w2c_l4Marker)(l4_word(place, 0), l4_word(place, 2), 8);
        W2C_CALL(w2c_l4MarkBox)(l4_word(place, 0), l4_word(place, 2), 8);
        W2C_CALL(w2c_l4ShowMap)(0, 0);
    }
    l4_putLong(place, 0, 0);
}

static void draw_slay_type(int16_t target, uint8_t *work)
{
    for (int16_t i = 0; i < 3; ++i) text_at((int16_t)(FIRST_LINE + 20 * i), 0x17, i);
    W2C_CALL(w2c_l4FormatOneFar)(work, TEXT_FORMAT, W2C_CALL(w2c_l4ArmyName)(target));
    W2C_CALL(w2c_l4TextCentredOwn)(MIDDLE, FIRST_LINE + 60, work);
    W2C_CALL(w2c_l4MapSides)(0, 0, -1, target, 1, 0);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
}

static void draw_destroy_armies(const uint8_t *quest, uint8_t *work)
{
    int16_t enemy = l4_word(quest, TARGET);
    text_at(FIRST_LINE, 0x18, 0);
    number_at(FIRST_LINE + 20, 0x18, 1, l4_word(quest, COUNT_A), work);
    centred(FIRST_LINE + 40, L4_SCENARIO + (uint32_t)(SCN_NAME_BYTES * enemy));
    text_at(FIRST_LINE + 70, 0x18, 2);
    number_at(FIRST_LINE + 90, 0x18, 3, l4_word(quest, COUNT_B), work);
    W2C_CALL(w2c_l4MapSides)(0, 0, enemy, -1, 1, 0);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
}

/* A city covers four tiles; three of them are looked at. */
static int city_seen(const uint8_t *city, const uint8_t *scenario, const uint8_t *seen)
{
    const uint8_t *tile = seen + 0x70 * l4_word(city, 2) + l4_word(city, 0);
    return !l4_word(scenario, HIDDEN_MAP) || (tile[0] | tile[0x70] | tile[0x71]) & SEEN;
}

static void draw_city(int16_t group, int16_t target, const uint8_t *hero, const uint8_t *scenario, const uint8_t *seen,
    const uint8_t *directions, uint8_t *work)
{
    const uint8_t *city = scenario + CITIES + CITY_BYTES * target;
    text_at(FIRST_LINE, group, 0);
    name_at(FIRST_LINE + 20, group, city_seen(city, scenario, seen) ? 1 : 2,
        L4_SCENARIO + CITIES + 4 + (uint32_t)(CITY_BYTES * target), work);
    text_at(FIRST_LINE + 40, group, 3);
    text_at(FIRST_LINE + 60, group, 4);
    text_at(FIRST_LINE + 90, group, 5);
    draw_way(FIRST_LINE + 110, hero, city, directions);
    draw_line(hero, city);
    W2C_CALL(w2c_l4CityMarker)(target, 8);
    W2C_CALL(w2c_l4CityBox)(target, 8);
}

static void draw_rob(const uint8_t *quest, uint8_t *work)
{
    text_at(FIRST_LINE, 0x1b, 0);
    number_at(FIRST_LINE + 20, 0x1b, 1, l4_word(quest, COUNT_A), work);
    text_at(FIRST_LINE + 40, 0x1b, 2);
    text_at(FIRST_LINE + 60, 0x1b, 3);
    text_at(FIRST_LINE + 90, 0x1b, 4);
    number_at(FIRST_LINE + 110, 0x1b, 5, l4_word(quest, COUNT_B), work);
}

void w2c_drawShowQuestDialog(uint8_t *scenario, const uint8_t *armies, const uint8_t *seen, const uint8_t *directions,
    uint8_t *work)
{
    const uint8_t *quest = quest_of(scenario), *hero = hero_of(scenario, armies);
    int16_t kind = l4_word(quest, KIND), target = l4_word(quest, TARGET);
    draw_heading(hero, scenario, work);
    if (kind == KILL_HERO) draw_kill_hero(target, hero, armies, directions, work);
    else if (kind == FIND_ITEM) draw_find_item(target, hero, scenario, directions, work);
    else if (kind == SLAY_TYPE) draw_slay_type(target, work);
    else if (kind == DESTROY_ARMIES) draw_destroy_armies(quest, work);
    else if (kind == TAKE_CITY || kind == RAZE_CITY)
        draw_city(kind == TAKE_CITY ? 0x19 : 0x1a, target, hero, scenario, seen, directions, work);
    else if (kind == ROB) draw_rob(quest, work);
    memset(work, 0, 80);
}

void w2c_closeShowQuestDialog(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RunGame)(0, 0);
}

void w2c_openQuestRewardDialog(int16_t kind, int16_t reward, uint8_t *menu_locked, const uint8_t *layout,
    const uint8_t *scenario, const uint8_t *armies)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(2);
    draw_scroll(layout);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(LEFT, 0x40, REWARD_TITLE);
    W2C_CALL(w2c_l4UseScreen)(17);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4SetLook)(0x14b, 1);
    W2C_CALL(w2c_l4DrawMap)(0, 0, 0, 0);
    W2C_CALL(w2c_l4RewardDetails)(kind, reward);
    show_hero(hero_of(scenario, armies));
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_drawQuestRewardDetails(int16_t kind, int16_t reward, const uint8_t *scenario, const uint8_t *armies,
    uint8_t *work)
{
    const uint8_t *hero = hero_of(scenario, armies), *site = scenario + SITES + SITE_BYTES * reward;
    int16_t group = (int16_t)(kind == REWARD_ITEM ? 0x1e : kind == REWARD_SITE ? 0x1d : 0x1f);
    draw_heading(hero, scenario, work);
    text_at(0xaf, 0x1c, 0);
    text_at(0xc3, 0x1c, 1);
    if (kind >= REWARD_ITEM && kind <= REWARD_ALLIES) {
        text_at(0xe1, group, 0);
        text_at(0xf5, group, 1);
    }
    if (kind == REWARD_ITEM) centred(0x109, L4_SCENARIO + SCN_ITEMS + (uint32_t)(SCN_ITEM_BYTES * reward));
    if (kind == REWARD_SITE) {
        centred(0x109, L4_SCENARIO + SITES + 4 + (uint32_t)(SITE_BYTES * reward));
        draw_line(hero, site);
        W2C_CALL(w2c_l4SiteMarker)(reward, 8);
        W2C_CALL(w2c_l4SiteBox)(reward, 8);
    }
    if (kind == REWARD_GOLD || kind == REWARD_ALLIES) {
        uint32_t what = kind == REWARD_GOLD ? GOLD_WORD : W2C_CALL(w2c_l4ArmyName)(ALLY_ARMY);
        W2C_CALL(w2c_l4FormatCountName)(work, W2C_CALL(w2c_l4Text)(0x1f, 2), reward, what);
        W2C_CALL(w2c_l4TextCentredOwn)(MIDDLE, 0x109, work);
    }
    memset(work, 0, 80);
}

void w2c_closeQuestRewardDialog(uint8_t **selected, uint8_t *group, const uint8_t *callback, uint8_t *work)
{
    W2C_CALL(w2c_l4DialogClose)();
    l4_putLong(group, 0, W2C_CALL(w2c_l4ArmiesAt)(l4_word(*selected, 0), l4_word(*selected, 2), work));
    if (l4_word(work, 0) > 0) {
        W2C_CALL(w2c_l4SortGroup)(l4_word(work, 0), 0);
        W2C_CALL(w2c_l4SelectGroup)(l4_long(group, 0));
    }
    W2C_CALL(w2c_l4RedrawGame)(1, 1, 1);
    if (l4_long(callback, 0)) W2C_CALL(w2c_l4QuestCallback)();
    l4_put(work, 0, 0);
}
