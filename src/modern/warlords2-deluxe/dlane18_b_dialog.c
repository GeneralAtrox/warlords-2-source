#include "dlane18_b.h"

/* The hero dialog of Deluxe 2.2.4 (8b30): opening, drawing and moving between the side's heroes.
   W3 0.10b War3/Herolst.cpp openHerolst, findHeroes, findNearest and draw_herolst. */

#define HANDLER(offset) L18B_FAR(0x43ea, offset)

enum { NO_DISTANCE = 1000, CENTRE_X = 0x17d, CENTRE_Y = 0x17f, SLOTS = 8, SLOT_LEFT = 0xfc, SLOT_TOP = 0x42 };
enum { CITY_NAMES = 0x1581, CITY_SIZE = 65, LABELS = 0x84, NEAREST_CITY_CLASS = 0xe };
enum { STRENGTH_FORMAT = 0x1d23, COMMAND_FORMAT = 0x1d27, LEVEL_FORMAT = 0x1d2b, EXPERIENCE_FORMAT = 0x1d2e };
enum { STRV_NAME = 1, STRV_LABELS = 2, STRV_NUMBER = 7, STRV_CITY = 8, STRV_STRENGTH = 9, STRV_COMMAND = 10,
       STRV_LEVEL = 11, STRV_EXPERIENCE = 12, ITEMS_AT_HERO = 6 };

/* Command by strength 0..9 (ds:0x1b3e). */
static const int16_t command_by_strength[L18B_MAX_STRENGTH + 1] = { 0, 0, 0, 0, 1, 1, 1, 2, 2, 3 };

static const uint8_t *army_record(const uint8_t *armies, int16_t army)
{
    return armies + (int32_t)L18B_ARMY_SIZE * army;
}

static void redraw(uint8_t *dialog)
{
    dialog[L18B_FRESH] = 0;
    W2D_CALL(w2d_l18b_drawDialog)();
    W2D_CALL(w2d_l18b_drawMap)();
    W2D_CALL(w2d_l18b_notifyView)();
}

/* 2.2.4 8b30:0000, W3 openHerolst. Lists the side's heroes (from the last army down) and opens the dialog on the
   one nearest the map centre; with no hero nothing opens. */
void w2d_openHeroDialog(uint8_t *dialog, uint8_t *lists, const uint8_t *state, const uint8_t *armies,
                        const int16_t *side)
{
    int16_t best = NO_DISTANCE;
    l18b_wr16(dialog, L18B_COUNT, 0);
    for (int16_t army = l18b_rd16(state, L18B_ARMY_COUNT); army-- != 0;) {
        const uint8_t *record = army_record(armies, army);
        if (record[4] == L18B_HERO_TYPE && (int8_t)record[5] == *side) {
            const int16_t count = l18b_rd16(dialog, L18B_COUNT);
            l18b_wr16(lists, (uint32_t)(L18B_HEROES + 2 * count), army);
            l18b_wr16(dialog, L18B_COUNT, (int16_t)(count + 1));
        }
    }
    if (l18b_rd16(dialog, L18B_COUNT) <= 0)
        return;
    for (int16_t i = 0; i < l18b_rd16(dialog, L18B_COUNT); ++i) {
        const uint8_t *record = army_record(armies, l18b_rd16(lists, (uint32_t)(L18B_HEROES + 2 * i)));
        const int16_t distance = W2D_CALL(w2d_l18b_distance)(l18b_rd16(state, CENTRE_X), l18b_rd16(state, CENTRE_Y),
                                                             l18b_rd16(record, 0), l18b_rd16(record, 2));
        if (distance < best) {
            best = distance;
            l18b_wr16(dialog, L18B_CURRENT, i);
        }
    }
    dialog[L18B_FRESH] = 0;
    W2D_CALL(w2d_l18b_drawDialog)();
    W2D_CALL(w2d_l18b_notifyView)();
    W2D_CALL(w2d_l18b_drawMap)();
}

/* 2.2.4 8b30:0830, W3 herolstEvent's next button. */
void w2d_heroDialogNext(uint8_t *dialog)
{
    const int16_t count = l18b_rd16(dialog, L18B_COUNT);
    l18b_wr16(dialog, L18B_CURRENT, (int16_t)((int16_t)(l18b_rd16(dialog, L18B_CURRENT) + 1) % count));
    redraw(dialog);
}

/* 2.2.4 8b30:0855, W3 herolstEvent's previous button. */
void w2d_heroDialogPrevious(uint8_t *dialog)
{
    const int16_t count = l18b_rd16(dialog, L18B_COUNT);
    l18b_wr16(dialog, L18B_CURRENT,
              (int16_t)((int16_t)(l18b_rd16(dialog, L18B_CURRENT) + count - 1) % count));
    redraw(dialog);
}

/* 2.2.4 8b30:0d74, W3 findNearest after a click on the map: the hero nearest (x, y), redrawn when it changes. */
void w2d_heroDialogPickNearest(int16_t x, int16_t y, uint8_t *dialog, const uint8_t *lists, const uint8_t *armies)
{
    int16_t best = NO_DISTANCE;
    const int16_t before = l18b_rd16(dialog, L18B_CURRENT);
    for (int16_t i = 0; i < l18b_rd16(dialog, L18B_COUNT); ++i) {
        const uint8_t *record = army_record(armies, l18b_rd16(lists, (uint32_t)(L18B_HEROES + 2 * i)));
        const int16_t distance = W2D_CALL(w2d_l18b_distance)(x, y, l18b_rd16(record, 0), l18b_rd16(record, 2));
        if (distance < best) {
            best = distance;
            l18b_wr16(dialog, L18B_CURRENT, i);
        }
    }
    if (before != l18b_rd16(dialog, L18B_CURRENT))
        redraw(dialog);
}

/* 2.2.4 8b30:0cbd: the small map with every hero marked, the current one highlighted. */
void w2d_drawHeroDialogMap(const uint8_t *dialog, const uint8_t *lists, const uint8_t *armies)
{
    const int16_t current = l18b_rd16(dialog, L18B_CURRENT);
    W2D_CALL(w2d_l18b_mapBegin)(0, 1, 0, 0);
    for (int16_t i = 0; i < l18b_rd16(dialog, L18B_COUNT); ++i) {
        const uint8_t *record = army_record(armies, l18b_rd16(lists, (uint32_t)(L18B_HEROES + 2 * i)));
        if (i != current)
            W2D_CALL(w2d_l18b_mapMark)(l18b_rd16(record, 0), l18b_rd16(record, 2), 0);
    }
    const uint8_t *hero = army_record(armies, l18b_hero(dialog, lists));
    W2D_CALL(w2d_l18b_mapMark)(l18b_rd16(hero, 0), l18b_rd16(hero, 2), 1);
    W2D_CALL(w2d_l18b_mapShow)(0, 0);
}

/* The picture of an army: a hero whose picture word is 1 uses the next picture. */
static int16_t army_picture(const uint8_t *state, const uint8_t *record)
{
    int16_t type = (int8_t)record[4];
    if (type == L18B_HERO_TYPE && l18b_rd16(state, (uint32_t)(int32_t)(L18B_HERO_PICTURES + 2 * (int8_t)record[10])) == 1)
        ++type;
    return type;
}

static void draw_army(int16_t type, const int16_t *side, int16_t slot)
{
    W2D_CALL(w2d_l18b_drawArmy)(type, *side, 0, (int16_t)(slot * 32 + SLOT_LEFT), SLOT_TOP, 0, 0, 0, 0, 1, 0, 0);
}

static void set_number(int16_t strv, int16_t format, int16_t value, uint8_t *text, uint32_t text_far)
{
    W2D_CALL(w2d_l18b_format)(text, L18B_DATA(format), value, 0);
    W2D_CALL(w2d_l18b_setStrv)(strv, text_far);
}

/* The hero's picture and the other armies on its square, then the empty slots. */
static void draw_armies(const uint8_t *state, const uint8_t *armies, const int16_t *side, const uint8_t *occupants,
                        const uint8_t *count, int16_t hero)
{
    const int16_t id = (int8_t)army_record(armies, hero)[10];
    draw_army((int16_t)(l18b_rd16(state, (uint32_t)(int32_t)(L18B_HERO_PICTURES + 2 * id)) + L18B_HERO_TYPE), side, 0);
    int16_t slot = 1;
    for (int16_t i = 0; i < l18b_rd16(count, 0); ++i) {
        const uint16_t offset = (uint16_t)l18b_rd16(occupants, (uint32_t)(4 * i));
        const uint16_t segment = (uint16_t)l18b_rd16(occupants, (uint32_t)(4 * i + 2));
        if (segment == L18B_ARMY_SEGMENT && offset == l18b_record(hero))
            continue;
        draw_army(army_picture(state, armies + (uint16_t)(offset - L18B_ARMY_BANK)), side, slot);
        ++slot;
    }
    for (; slot < SLOTS; ++slot) {
        W2D_CALL(w2d_l18b_paintRect)((int16_t)(slot * 32 + SLOT_LEFT), SLOT_TOP, (int16_t)(slot * 32 + SLOT_LEFT + 32),
                                     SLOT_TOP + 30);
        draw_army(-1, side, slot);
    }
}

/* 2.2.4 8b30:00db, W3 draw_herolst: opens the dialog (or repaints it when a window is up) and sets its texts. The
   item lists are filled by the item query (operation 6) and w2d_listHeroDialogItems. count is the frame word
   w2d_collectArmiesAt fills. */
void w2d_drawHeroDialog(const uint8_t *dialog, const uint8_t *lists, const uint8_t *state, const uint8_t *armies,
                        const int16_t *side, const int16_t *windows, const int16_t *strings,
                        const uint8_t *occupants, uint8_t *count, uint8_t *text, uint32_t text_far)
{
    const int16_t hero = l18b_hero(dialog, lists);
    const uint8_t *record = army_record(armies, hero);
    const uint32_t far = L18B_FAR(L18B_ARMY_SEGMENT, l18b_record(hero));
    const int16_t x = l18b_rd16(record, 0), y = l18b_rd16(record, 2);
    W2D_CALL(w2d_l18b_collectArmies)(x, y, count);
    const int16_t city_here = W2D_CALL(w2d_l18b_cityAt)(x, y);
    const int16_t city = W2D_CALL(w2d_l18b_nearestCity)(x, y, NEAREST_CITY_CLASS, 1);
    if (*windows > 0)
        W2D_CALL(w2d_l18b_paintRect)(0, 0x11e, 0x48, 0x15);
    else
        W2D_CALL(w2d_l18b_openDialog)(L18B_DIALOG, HANDLER(0x75), HANDLER(0x7a), HANDLER(0x66), HANDLER(0x6b),
                                      HANDLER(0x70));
    const int16_t id = (int8_t)record[10];
    W2D_CALL(w2d_l18b_setStrv)(STRV_NAME, L18B_FAR(L18B_STATE_SEGMENT, L18B_HERO_NAMES + 20 * id));
    draw_armies(state, armies, side, occupants, count, hero);
    W2D_CALL(w2d_l18b_setStrv)(STRV_LABELS, W2D_CALL(w2d_l18b_stringText)(*strings, LABELS, city_here < 0 ? 0 : 1));
    for (int16_t label = 2; label <= 5; ++label)
        W2D_CALL(w2d_l18b_setStrv)((int16_t)(label + 1), W2D_CALL(w2d_l18b_stringText)(*strings, LABELS, label));
    W2D_CALL(w2d_l18b_format)(text, W2D_CALL(w2d_l18b_stringText)(*strings, LABELS, 6),
                              (int16_t)(l18b_rd16(dialog, L18B_CURRENT) + 1), l18b_rd16(dialog, L18B_COUNT));
    W2D_CALL(w2d_l18b_setStrv)(STRV_NUMBER, text_far);
    int16_t strength = (int16_t)((int8_t)record[8] + W2D_CALL(w2d_l18b_itemStrength)(far));
    if (strength > L18B_MAX_STRENGTH)
        strength = L18B_MAX_STRENGTH;
    const int16_t command = (int16_t)(command_by_strength[strength] + W2D_CALL(w2d_l18b_itemCommand)(far));
    W2D_CALL(w2d_l18b_setStrv)(STRV_CITY, L18B_FAR(L18B_STATE_SEGMENT, CITY_NAMES + CITY_SIZE * city));
    set_number(STRV_STRENGTH, STRENGTH_FORMAT, W2D_CALL(w2d_l18b_itemStrength)(far), text, text_far);
    set_number(STRV_COMMAND, COMMAND_FORMAT, command, text, text_far);
    const uint8_t level = state[(int32_t)L18B_HERO_LEVELS + id];
    set_number(STRV_LEVEL, LEVEL_FORMAT, (int16_t)((level & 3) + 1), text, text_far);
    set_number(STRV_EXPERIENCE, EXPERIENCE_FORMAT, (int16_t)(level >> 2), text, text_far);
    W2D_CALL(w2d_l18b_itemQuery)(ITEMS_AT_HERO, 0, 0, far);
    W2D_CALL(w2d_l18b_listItems)();
}
