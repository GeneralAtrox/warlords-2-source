#include "hero_dialogs.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

/* offer, from ds:0x44d0, and layout, from ds:0x1110 */
enum { WOMAN = 0, NAME = 2, CITY = 28 };
enum { PRICE = 0, PICTURE = 2, PICTURE_AT = 10, PICTURE_FRAME = 14, HEADING = 22, LINES = 26, NAME_BOX = 42,
    NAME_FRAME = 50, MAN_ICON = 58, WOMAN_ICON = 62, MAN_TEXT = 66, WOMAN_TEXT = 70, LINE_BYTES = 50 };
enum { CITIES = 0x157d, CITY_BYTES = 65, CITY_NAME = 4, GOLD = 0x185, HELP_WANTED = 0x12e, HELP_SHOWN = 0x134 };
enum { ARMY_COUNT = 0x181, HERO_NAMES = 0x223, HERO_WOMAN = 0x593, HERO_LEVEL = 0x5e3, ARMY_BYTES = 22, HERO_ARMY = 0x1c };

/* The four lines, STRING group 0x61: the first turn's or a later one's, for a man or a woman. */
static void write_lines(uint8_t *lines, int16_t turn, const uint8_t *offer, const uint8_t *layout,
    const uint8_t *scenario)
{
    uint32_t city = L4_SCENARIO + CITIES + CITY_NAME + (uint32_t)(CITY_BYTES * l4_word(offer, CITY));
    int16_t gold = l4_word(scenario, GOLD + 20 * l4_word(scenario, SCN_SIDE));
    int16_t first = (int16_t)(l4_word(offer, WOMAN) ? 8 : 0);
    if (turn != 1) first += 4;
    for (int16_t i = 0; i < 4; ++i) {
        uint8_t *line = lines + LINE_BYTES * i;
        uint32_t text = W2C_CALL(w2c_l4Text)(0x61, first + i);
        if (i == (turn == 1 ? 3 : 0)) W2C_CALL(w2c_l4FormatOneFar)(line, text, city);
        else if (turn == 1 || i == 3) W2C_CALL(w2c_l4FormatText)(line, text);
        else W2C_CALL(w2c_l4FormatCount)(line, text, i == 1 ? l4_word(layout, PRICE) : gold);
    }
}

static void part_at(int16_t picture, const uint8_t *from, const uint8_t *to)
{
    W2C_CALL(w2c_l4Part)(picture, l4_word(from, 0), l4_word(from, 2), l4_word(from, 4), l4_word(from, 6),
        l4_word(to, 0), l4_word(to, 2));
}

static void draw_picture(const uint8_t *offer, const uint8_t *layout)
{
    part_at(l4_word(offer, WOMAN) ? 0x22 : 0x21, layout + PICTURE, layout + PICTURE_AT);
}

static void draw_lines(const uint8_t *lines, const uint8_t *layout)
{
    W2C_CALL(w2c_l4Font)(2, 15, 14, 3);
    for (int i = 0; i < 4; ++i)
        W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, LINES + 4 * i), l4_word(layout, LINES + 4 * i + 2),
            lines + LINE_BYTES * i);
}

/* The two round buttons: the chosen one is filled. */
static void draw_icons(const uint8_t *offer, const uint8_t *layout, const uint8_t *icons)
{
    int woman = l4_word(offer, WOMAN) != 0;
    part_at(8, icons + 8 * woman, layout + MAN_ICON);
    part_at(8, icons + 8 * !woman, layout + WOMAN_ICON);
}

static void draw_frame(const uint8_t *layout, int at)
{
    uint64_t area = l4_rect(l4_word(layout, at), l4_word(layout, at + 2), l4_word(layout, at + 4), l4_word(layout, at + 6));
    W2C_CALL(w2c_l4Pen)(0);
    W2C_CALL(w2c_l4Frame)(&area);
}

static void draw_labels(const uint8_t *layout)
{
    uint32_t man = W2C_CALL(w2c_l4Text)(0x62, 0);
    W2C_CALL(w2c_l4TextRight)(l4_word(layout, MAN_TEXT), l4_word(layout, MAN_TEXT + 2), man);
    uint32_t woman = W2C_CALL(w2c_l4Text)(0x62, 1);
    W2C_CALL(w2c_l4TextRight)(l4_word(layout, WOMAN_TEXT), l4_word(layout, WOMAN_TEXT + 2), woman);
}

void w2c_openHeroOfferDialog(uint8_t *menu_locked, const uint8_t *offer, const uint8_t *layout, const uint8_t *icons,
    uint8_t *scenario, uint8_t *work)
{
    const uint8_t *city = scenario + CITIES + CITY_BYTES * l4_word(offer, CITY);
    W2C_CALL(w2c_l4MouseHide)();
    int16_t turn = W2C_CALL(w2c_l4GameTurn)();
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4DialogOpen)(2);
    W2C_CALL(w2c_l4DrawMap)(1, 1, 0, 0);
    W2C_CALL(w2c_l4Figure)(l4_word(city, 0), l4_word(city, 2), 1);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
    W2C_CALL(w2c_l4HeroName)();
    write_lines(work, turn, offer, layout, scenario);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, HEADING), l4_word(layout, HEADING + 2), W2C_CALL(w2c_l4Text)(0x5f, 0));
    draw_picture(offer, layout);
    draw_frame(layout, PICTURE_FRAME);
    draw_lines(work, layout);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4TextBox)(l4_word(layout, NAME_BOX), l4_word(layout, NAME_BOX + 2), l4_word(layout, NAME_BOX + 4),
        l4_word(layout, NAME_BOX + 6), offer + NAME);
    draw_frame(layout, NAME_FRAME);
    draw_icons(offer, layout, icons);
    draw_labels(layout);
    W2C_CALL(w2c_l4UseScreen)(12);
    W2C_CALL(w2c_l4OfferLooks)();
    W2C_CALL(w2c_l4MouseShow)();
    if (l4_word(scenario, HELP_WANTED) && !(scenario[HELP_SHOWN] & 1)) {
        scenario[HELP_SHOWN] |= 1;
        W2C_CALL(w2c_l4HelpPages)(W2C_CALL(w2c_l4FileText)(0x19, 0));
    }
    memset(work, 0, 4 * LINE_BYTES);
}

void w2c_setHeroOfferDialogLooks(const uint8_t *offer)
{
    int woman = l4_word(offer, WOMAN) != 0;
    W2C_CALL(w2c_l4SetLook)(0x11f, 1);
    W2C_CALL(w2c_l4SetLook)(0x121, 1);
    W2C_CALL(w2c_l4SetLook)(0x122, (int16_t)woman);
    W2C_CALL(w2c_l4SetLook)(0x123, (int16_t)!woman);
    W2C_CALL(w2c_l4SetLook)(0x120, W2C_CALL(w2c_l4GameTurn)() == 1 ? 2 : 1);
}

void w2c_acceptHeroOffer(const uint8_t *offer)
{
    W2C_CALL(w2c_l4Recruit)(offer + NAME, l4_word(offer, WOMAN));
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(1, 0, 1);
    W2C_CALL(w2c_l4Production)(1);
}

void w2c_rejectHeroOffer(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
    W2C_CALL(w2c_l4Production)(1);
}

void w2c_editOfferedHeroName(uint8_t *offer, const uint8_t *layout)
{
    const uint8_t *box = layout + NAME_BOX;
    W2C_CALL(w2c_l4TextInput)(l4_word(box, 0), l4_word(box, 2), l4_word(box, 4), l4_word(box, 6), offer + NAME, 15,
        (int16_t)(l4_word(box, 4) - 32));
    W2C_CALL(w2c_l4OfferLooks)();
}

void w2c_drawHeroOfferDialog(int16_t kind, uint8_t *offer, const uint8_t *layout, const uint8_t *icons,
    const uint8_t *scenario, uint8_t *work)
{
    l4_put(offer, WOMAN, kind);
    W2C_CALL(w2c_l4MouseHide)();
    draw_picture(offer, layout);
    write_lines(work, W2C_CALL(w2c_l4GameTurn)(), offer, layout, scenario);
    draw_lines(work, layout);
    draw_icons(offer, layout, icons);
    W2C_CALL(w2c_l4OfferLooks)();
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 4 * LINE_BYTES);
}

static void draw_columns(void)
{
    static const int16_t x[6] = {0x80, 0x110, 0x188, 0x1b8, 0x1e8, 0x218};
    for (int16_t i = 0; i < 6; ++i) {
        uint32_t text = W2C_CALL(w2c_l4Text)(0x68, 1 + i);
        if (i < 2) W2C_CALL(w2c_l4TextAt)(x[i], 0x69, text);
        else W2C_CALL(w2c_l4TextCentred)(x[i], 0x69, text);
    }
}

static void number_at(int16_t x, int16_t y, int number, uint8_t *work)
{
    if (number < 0) strcpy((char *)work, "-");
    else sprintf((char *)work, "%d", number);
    W2C_CALL(w2c_l4TextCentredOwn)(x, y, work);
}

static void draw_hero(int16_t y, const uint8_t *army, const uint8_t *scenario, uint8_t *work)
{
    static const int8_t next_level[4] = {15, 30, 60, -1};
    int hero = (int8_t)army[10], experience = scenario[HERO_LEVEL + hero], level = experience & 3;
    int16_t side = l4_word(scenario, SCN_SIDE);
    W2C_CALL(w2c_l4ArmySprite)(HERO_ARMY, side, L4_SCREEN, 0x58, y, 0, 0, 0, 0, level == 3 ? side + 2 : 1, 0, 0);
    W2C_CALL(w2c_l4TextAt)(0x80, y + 6, L4_SCENARIO + HERO_NAMES + (uint32_t)(20 * hero));
    uint32_t title = W2C_CALL(w2c_l4Text)(l4_word(scenario, HERO_WOMAN + 2 * hero) ? 0x64 : 0x63, (int16_t)level);
    W2C_CALL(w2c_l4TextAt)(0x110, y + 6, title);
    number_at(0x188, y + 6, experience >> 2, work);
    number_at(0x1b8, y + 6, next_level[level], work);
    sprintf((char *)work, "%d", (int8_t)army[8]);
    W2C_CALL(w2c_l4TextCentredOwn)(0x1e8, y + 6, work);
    sprintf((char *)work, "%d", (int8_t)army[6]);
    W2C_CALL(w2c_l4TextCentredOwn)(0x218, y + 6, work);
}

void w2c_openHeroesReportDialog(uint8_t *menu_locked, const uint8_t *scenario, const uint8_t *armies, uint8_t *work)
{
    int16_t side = l4_word(scenario, SCN_SIDE), shown = 0;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(0);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(0x1c);
    W2C_CALL(w2c_l4SetLook)(0x1d5, 1);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(320, 0x3f, W2C_CALL(w2c_l4Text)(0x68, 0));
    W2C_CALL(w2c_l4Font)(2, l4_word(scenario, SCN_INK + 2 * side), l4_word(scenario, SCN_EDGE + 2 * side), 3);
    draw_columns();
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    for (int level = 3; level >= 0; --level)
        for (int i = l4_word(scenario, ARMY_COUNT) - 1; i >= 0; --i) {
            const uint8_t *army = armies + ARMY_BYTES * i;
            if (army[4] != HERO_ARMY || (int8_t)army[5] != side) continue;
            if ((scenario[HERO_LEVEL + (int8_t)army[10]] & 3) != level) continue;
            draw_hero((int16_t)(0x80 + 30 * shown++), army, scenario, work);
        }
    for (; shown < 6; ++shown)
        W2C_CALL(w2c_l4ArmySprite)(-1, side, L4_SCREEN, 0x58, (int16_t)(0x80 + 30 * shown), 0, 0, 0, 0, 1, 0, 0);
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 20);
}

void w2c_closeHeroesReportDialog(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
    W2C_CALL(w2c_l4MouseShow)();
}
