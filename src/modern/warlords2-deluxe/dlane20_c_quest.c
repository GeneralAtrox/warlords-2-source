#include "dlane20_c.h"

/* The quest dialog of Deluxe 2.2.4 (overlay segment 9fbe, dialog 0x1a): the side's quest (12-byte record at
   3ba8:0x1103 + 12 * side: active, type, hero army, target, amount, tally) described in seven text slots, with the
   hero's line to the target on the small map. The texts come from the string file (handle ds:0x00af), groups
   0x16-0x1c by quest type; the formatted ones are written into the original's frame buffer (bp-0x62), which the
   C is given as a block together with the far address the original passes. */

enum { DIALOG = 0x1a, NO_QUEST = 0x15, MAP_COLOR = 0x39, TITLE_COLOR = 0x63 };
enum { NAME_SIZE = 20, HERO_NAMES = 0x223, ITEMS = 0xce9, ITEM_SIZE = 29, ITEM_PLACE = 22, ITEM_HOLDER = 23 };
enum { RUINS = 0x811, RUIN_SIZE = 31, RUIN_SEEN = 29, CITIES = 0x157d, CITY_SIZE = 65, CITY_NAME = 4 };
enum { HIDDEN_MAP = 0x124, MAP_WIDTH = 0x70, TILE_SEEN = 0x20, QUEST_TITLE = 0x2498, NAME_FORMAT = 0x24a3 };
enum { KILL_HERO = 0, FIND_ITEM, SLAY_TYPE, SLAY_SIDE, OCCUPY_CITY, RAZE_CITY, TALLY };
enum { PLACE_HERO = 1, PLACE_RUIN = 2, PLACE_GROUND = 3 };
enum { SLOT_TITLE = 1, SLOT_DIRECTION = 7 };

#define HANDLER(offset) L20C_FAR(0x4487, offset)
#define GAME_FAR(offset) L20C_FAR(L20C_GAME_SEGMENT, offset)

typedef struct QuestView {
    uint8_t *game;
    const uint8_t *armies, *directions, *tiles, *hero;
    int16_t viewer, strings;
    uint8_t *text, *spot;
    uint32_t text_far;
} QuestView;

static const uint8_t *army_record(const uint8_t *armies, int16_t army)
{
    return armies + (uint16_t)(L20C_ARMY_SIZE * army);
}

/* 2.2.4 9fbe:0000: with the side's quest active and its hero alive on the map, opens the dialog, starts the small
   map, describes the quest (9fbe:014a), marks the hero and shows the map; otherwise the "no quest" message. */
void w2d_openQuestDialog(const uint8_t *game, const uint8_t *armies, const int16_t *viewer, const int16_t *strings,
                         uint8_t *picking)
{
    const uint8_t *quest = game + (uint16_t)(L20C_QUESTS + L20C_QUEST_SIZE * *viewer);
    const uint8_t *hero = army_record(armies, l20c_rd16(quest, L20C_QUEST_HERO));
    if (!l20c_rd16(quest, L20C_QUEST_ACTIVE) || l20c_rd16(hero, L20C_ARMY_X) < 0 || l20c_rd16(hero, L20C_ARMY_Y) < 0 ||
        hero[L20C_ARMY_TYPE] != L20C_HERO_TYPE) {
        W2D_CALL(w2d_l20_c_message)(W2D_CALL(w2d_l20_c_stringText)(*strings, NO_QUEST, -1), 0, 0);
        return;
    }
    *picking = 0;
    W2D_CALL(w2d_l20_c_openDialog)(DIALOG, HANDLER(0x48), HANDLER(0x4d), HANDLER(0x39), HANDLER(0x3e),
                                   HANDLER(0x43));
    W2D_CALL(w2d_l20_c_mapBegin)(0, 0, 0, 0);
    W2D_CALL(w2d_l20_c_drawQuest)();
    W2D_CALL(w2d_l20_c_mapMark)(l20c_rd16(hero, L20C_ARMY_X), l20c_rd16(hero, L20C_ARMY_Y), 1);
    W2D_CALL(w2d_l20_c_mapShow)(0, 0);
    W2D_CALL(w2d_l20_c_notifyView)();
}

static uint32_t text_of(const QuestView *v, int16_t group, int16_t line)
{
    return W2D_CALL(w2d_l20_c_stringText)(v->strings, group, line);
}

static void show_text(const QuestView *v, int16_t slot, int16_t group, int16_t line)
{
    W2D_CALL(w2d_l20_c_setStrv)(slot, text_of(v, group, line));
}

/* Borland sprintf into the frame buffer with one argument, then the buffer into a slot. A one-word argument is
   passed with a zero high word: the original leaves its saved SI there, 0 when the dialog runs. */
static void show_format(const QuestView *v, int16_t slot, uint32_t format, uint32_t argument)
{
    W2D_CALL(w2d_l20_c_format)(v->text, format, argument);
    W2D_CALL(w2d_l20_c_setStrv)(slot, v->text_far);
}

static void show_number(const QuestView *v, int16_t slot, int16_t group, int16_t line, int16_t number)
{
    show_format(v, slot, text_of(v, group, line), (uint16_t)number);
}

/* The compass direction from the hero to (x, y): far pointers to "north".."northwest" at ds:0x1a88. */
static void show_direction(const QuestView *v, int16_t x, int16_t y)
{
    const int16_t way = W2D_CALL(w2d_l20_c_direction)(l20c_rd16(v->hero, L20C_ARMY_X),
                                                      l20c_rd16(v->hero, L20C_ARMY_Y), x, y);
    const uint16_t at = (uint16_t)(4 * way);
    W2D_CALL(w2d_l20_c_setStrv)(SLOT_DIRECTION, L20C_FAR(l20c_rd16(v->directions, (uint16_t)(at + 2)),
                                                         l20c_rd16(v->directions, at)));
}

static void line_to(const QuestView *v, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l20_c_line)(l20c_rd16(v->hero, L20C_ARMY_X), l20c_rd16(v->hero, L20C_ARMY_Y), x, y, MAP_COLOR);
}

/* Type 0: kill the hero army target (text group 0x16). */
static void kill_hero(const QuestView *v, int16_t target)
{
    const uint8_t *victim = army_record(v->armies, target);
    const uint32_t record = L20C_FAR(L20C_ARMY_SEGMENT, L20C_ARMY_BANK + L20C_ARMY_SIZE * target);
    const int16_t x = l20c_rd16(victim, L20C_ARMY_X), y = l20c_rd16(victim, L20C_ARMY_Y);
    show_text(v, 2, 0x16, 0);
    show_text(v, 3, 0x16, 1);
    show_format(v, 4, text_of(v, 0x16, 2), GAME_FAR(NAME_SIZE * (int8_t)victim[L20C_ARMY_OWNER]));
    W2D_CALL(w2d_l20_c_setStrv)(5, GAME_FAR(HERO_NAMES + NAME_SIZE * (int8_t)victim[L20C_ARMY_HERO]));
    show_text(v, 6, 0x16, 3);
    show_direction(v, x, y);
    line_to(v, x, y);
    W2D_CALL(w2d_l20_c_pointOf)(record, MAP_COLOR);
    W2D_CALL(w2d_l20_c_boxOf)(record, MAP_COLOR);
    W2D_CALL(w2d_l20_c_mapShow)(0, 0);
}

/* Type 1: find the item target (group 0x17). An item in a ruin marks the ruin as seen by the side; one with a
   hero, in a ruin or on the ground is drawn on the small map. */
static void find_item(const QuestView *v, int16_t target)
{
    const uint16_t item = (uint16_t)(ITEMS + ITEM_SIZE * target);
    show_text(v, 2, 0x17, 0);
    show_text(v, 3, 0x17, 1);
    W2D_CALL(w2d_l20_c_setStrv)(4, GAME_FAR(item));
    show_text(v, 6, 0x17, 2);
    W2D_CALL(w2d_l20_c_itemLocation)(target, v->spot + 2, v->spot);
    const int16_t x = l20c_rd16(v->spot, 2), y = l20c_rd16(v->spot, 0);
    show_direction(v, x, y);
    const int8_t place = (int8_t)v->game[(uint16_t)(item + ITEM_PLACE)];
    if (place == PLACE_RUIN) {
        const int16_t ruin = l20c_rd16(v->game, (uint16_t)(item + ITEM_HOLDER));
        uint8_t *seen = v->game + (uint16_t)(RUINS + RUIN_SEEN + RUIN_SIZE * ruin);
        const uint16_t mask = (uint16_t)(1u << ((uint8_t)v->viewer & 0x1f));
        seen[0] |= (uint8_t)mask;
        seen[1] |= (uint8_t)(mask >> 8);
    }
    if (place != PLACE_HERO && place != PLACE_RUIN && place != PLACE_GROUND)
        return;
    line_to(v, x, y);
    W2D_CALL(w2d_l20_c_point)(x, y, MAP_COLOR);
    W2D_CALL(w2d_l20_c_box)(x, y, MAP_COLOR);
    W2D_CALL(w2d_l20_c_mapShow)(0, 0);
}

/* Type 2: slay armies of the army type target (group 0x18; 9d28:0x160e names the type). */
static void slay_type(const QuestView *v, int16_t target)
{
    show_text(v, 2, 0x18, 0);
    show_text(v, 3, 0x18, 1);
    show_text(v, 4, 0x18, 2);
    show_format(v, 5, L20C_FAR(L20C_DATA_SEGMENT, NAME_FORMAT), W2D_CALL(w2d_l20_c_typeName)(target));
    W2D_CALL(w2d_l20_c_mapArmies)(0, 0, -1, target, 1, 0);
    W2D_CALL(w2d_l20_c_mapShow)(0, 0);
}

/* Type 3: slay armies of the side target (group 0x19), with the amount and the tally. */
static void slay_side(const QuestView *v, const uint8_t *quest, int16_t target)
{
    show_text(v, 2, 0x19, 0);
    show_number(v, 3, 0x19, 1, l20c_rd16(quest, L20C_QUEST_AMOUNT));
    W2D_CALL(w2d_l20_c_setStrv)(4, GAME_FAR(NAME_SIZE * target));
    show_text(v, 6, 0x19, 2);
    show_number(v, 7, 0x19, 3, l20c_rd16(quest, L20C_QUEST_COUNT));
    W2D_CALL(w2d_l20_c_mapArmies)(0, 0, target, -1, 1, 0);
    W2D_CALL(w2d_l20_c_mapShow)(0, 0);
}

/* Types 4 and 5: occupy or raze the city target (groups 0x1a, 0x1b). On a hidden map, a city none of whose
   squares (x, y), (x + 1, y + 1) and (x, y + 1) the side has seen uses line 2 of the group instead of line 1. */
static void city_quest(const QuestView *v, int16_t target, int16_t group)
{
    const uint16_t city = (uint16_t)(CITIES + CITY_SIZE * target);
    const int16_t x = l20c_rd16(v->game, city), y = l20c_rd16(v->game, (uint16_t)(city + 2));
    int16_t line = 1;
    if (l20c_rd16(v->game, HIDDEN_MAP)) {
        const uint16_t at = (uint16_t)(y * MAP_WIDTH + x);
        if (!(v->tiles[at] & TILE_SEEN) && !(v->tiles[(uint16_t)(at + MAP_WIDTH + 1)] & TILE_SEEN) &&
            !(v->tiles[(uint16_t)(at + MAP_WIDTH)] & TILE_SEEN))
            line = 2;
    }
    show_text(v, 2, group, 0);
    show_format(v, 3, text_of(v, group, line), GAME_FAR(city + CITY_NAME));
    show_text(v, 4, group, 3);
    show_text(v, 5, group, 4);
    show_text(v, 6, group, 5);
    show_direction(v, x, y);
    line_to(v, x, y);
    W2D_CALL(w2d_l20_c_cityPoint)(target, MAP_COLOR);
    W2D_CALL(w2d_l20_c_cityBox)(target, MAP_COLOR);
}

/* Type 6: an amount and a tally (group 0x1c); nothing on the map. */
static void tally(const QuestView *v, const uint8_t *quest)
{
    show_text(v, 2, 0x1c, 0);
    show_number(v, 3, 0x1c, 1, l20c_rd16(quest, L20C_QUEST_AMOUNT));
    show_text(v, 4, 0x1c, 2);
    show_text(v, 5, 0x1c, 3);
    show_text(v, 6, 0x1c, 4);
    show_number(v, 7, 0x1c, 5, l20c_rd16(quest, L20C_QUEST_COUNT));
}

/* 2.2.4 9fbe:014a: the title "<hero>'s Quest" (ds:0x2498), the rule under it, then the type's texts (jump table
   at 9fbe:0b76; types above 6 show nothing more). spot is the frame's y (bp-4) and x (bp-2) words. */
void w2d_drawQuestDialog(uint8_t *game, const uint8_t *armies, const int16_t *viewer, const int16_t *strings,
                         const uint8_t *directions, const uint8_t *tiles, uint8_t *text, uint8_t *spot,
                         uint32_t text_far)
{
    const uint8_t *quest = game + (uint16_t)(L20C_QUESTS + L20C_QUEST_SIZE * *viewer);
    const QuestView view = { game, armies, directions, tiles, army_record(armies, l20c_rd16(quest, L20C_QUEST_HERO)),
                             *viewer, *strings, text, spot, text_far };
    const int16_t target = l20c_rd16(quest, L20C_QUEST_TARGET);
    show_format(&view, SLOT_TITLE, L20C_FAR(L20C_DATA_SEGMENT, QUEST_TITLE),
                GAME_FAR(HERO_NAMES + NAME_SIZE * (int8_t)view.hero[L20C_ARMY_HERO]));
    W2D_CALL(w2d_l20_c_setColor)(TITLE_COLOR);
    W2D_CALL(w2d_l20_c_hline)(0x12c, 0x5f, 0xa0);
    switch ((uint16_t)l20c_rd16(quest, L20C_QUEST_TYPE)) {
    case KILL_HERO:
        kill_hero(&view, target);
        break;
    case FIND_ITEM:
        find_item(&view, target);
        break;
    case SLAY_TYPE:
        slay_type(&view, target);
        break;
    case SLAY_SIDE:
        slay_side(&view, quest, target);
        break;
    case OCCUPY_CITY:
        city_quest(&view, target, 0x1a);
        break;
    case RAZE_CITY:
        city_quest(&view, target, 0x1b);
        break;
    case TALLY:
        tally(&view, quest);
        break;
    default:
        break;
    }
}
