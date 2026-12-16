#include "lane6_cd_local.h"
#include <string.h>

/* The city dialog's draw (7204:06de, auto_ui_city_info). W3 0.10b: War3/Prodcty.cpp draw_prodcty and
 * War3/Build.cpp draw_build. Modes 0 (information), 1 (buying) and 4 (a site) are here, 2 and 3 in
 * lane6_city_draw2.c. */

/* Whether the city's tile is a city tile (terrain kind 10). */
static int on_city_tile(const L6cdView *v)
{
    uint16_t at = (uint16_t)(l6_word(v->city, 2) * 0xe0 + l6_word(v->city, 0) * 2);
    return v->scenario[L6CD_TERRAIN + v->tiles[at]] == 10;
}

/* The owner's shield at the place of the side whose capital the city is. */
void l6cd_capital(const L6cdView *v, int16_t x, int16_t y)
{
    for (int16_t side = 0; side < 8; ++side) {
        int at = L6CD_CAPITAL + 20 * side;
        if (l6_word(v->city, 0) == l6_word(v->scenario, at) && l6_word(v->city, 2) == l6_word(v->scenario, at + 2)) {
            W2C_CALL(w2c_l6Shield)(side, 4, L6_DS(L6CD_SCREEN_OFFSET), x, y);
            return;
        }
    }
}

/* The owner's shield twice, then the gold, the line's byte and the owner (STRING 0x74). */
static void city_lines(const L6cdView *v)
{
    uint8_t *text = v->work + L6CD_TEXT;
    W2C_CALL(w2c_l6Shield)(v->owner, 0, L6_DS(L6CD_SCREEN_OFFSET), l6cd_at(v, 0xea0), l6cd_at(v, 0xea2));
    W2C_CALL(w2c_l6Shield)(v->owner, 0, L6_DS(L6CD_SCREEN_OFFSET), l6cd_at(v, 0xea4), l6cd_at(v, 0xea6));
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    int16_t gold = on_city_tile(v) ? l6_word(v->city, L6CD_GOLD) : 0;
    W2C_CALL(w2c_l6FormatWord)(text, W2C_CALL(w2c_l6Text)(0x74, 0), gold);
    W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xea8), l6cd_at(v, 0xeaa), text);
    int16_t line = on_city_tile(v) ? l6cd_byte(v, L6CD_LINE) : 0;
    W2C_CALL(w2c_l6FormatWord)(text, W2C_CALL(w2c_l6Text)(0x74, 1), line);
    W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xeac), l6cd_at(v, 0xeae), text);
    if (!on_city_tile(v)) {
        W2C_CALL(w2c_l6CdCopy)(text, W2C_CALL(w2c_l6Text)(0x74, 2));
    } else if (v->owner == 15) {
        W2C_CALL(w2c_l6CdCopy)(text, W2C_CALL(w2c_l6Text)(0x74, 3));
    } else {
        uint32_t owner = W2C_CALL(w2c_l6Text)(0x74, 4);
        W2C_CALL(w2c_l6FormatOneFar)(text, owner, L6_SCENARIO(v->owner * 20));
    }
    W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xeb0), l6cd_at(v, 0xeb2), text);
}

/* The city or site picture's three lines of text (7204:1f06 fills them). */
static void picture_lines(const L6cdView *v, int16_t picture)
{
    uint8_t *lines = v->work + L6CD_LINES;
    W2C_CALL(w2c_l6CdCityLines)(picture, v->index, lines, lines + L6CD_LINE_BYTES, lines + 2 * L6CD_LINE_BYTES);
    for (int i = 0; i < 3; ++i)
        W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xec8 + 4 * i), l6cd_at(v, 0xeca + 4 * i), lines + L6CD_LINE_BYTES * i);
}

/* Mode 0: the city's armies when the side may see them, else the four map tiles in a frame. */
static void draw_information(const L6cdView *v)
{
    l6cd_heading(v);
    city_lines(v);
    if (on_city_tile(v) && (!l6_word(v->scenario, L6CD_HIDDEN) || v->owner == v->side)) {
        for (int i = 0; i < 4; ++i)
            l6cd_army(l6cd_byte(v, L6_CITY_TYPES + i), v->owner, l6cd_at(v, 0xf18 + 4 * i), l6cd_at(v, 0xf1a + 4 * i));
    } else {
        uint64_t frame = (uint64_t)0x137 | (uint64_t)0xa9 << 16 | (uint64_t)0xf2 << 32 | (uint64_t)0x58 << 48;
        uint64_t box = (uint64_t)0x136 | (uint64_t)0xa8 << 16 | (uint64_t)0xf4 << 32 | (uint64_t)0x5a << 48;
        W2C_CALL(w2c_l6Pen)(0);
        W2C_CALL(w2c_l6Frame)(&frame);
        W2C_CALL(w2c_l6Box)(&box, 4, 2);
        W2C_CALL(w2c_l6Part)(0x37, 0, 0, 0xf0, 0x56, 0x138, 0xaa);
        uint16_t at = (uint16_t)(l6_word(v->city, 2) * 0xe0 + l6_word(v->city, 0) * 2);
        W2C_CALL(w2c_l6CdTile)(v->tiles[at], L6_DS(L6CD_SCREEN_OFFSET), 0x188, 0xb0);
        W2C_CALL(w2c_l6CdTile)(v->tiles[(uint16_t)(at + 0xe0)], L6_DS(L6CD_SCREEN_OFFSET), 0x188, 0xd8);
        W2C_CALL(w2c_l6CdTile)(v->tiles[(uint16_t)(at + 2)], L6_DS(L6CD_SCREEN_OFFSET), 0x1b0, 0xb0);
        W2C_CALL(w2c_l6CdTile)(v->tiles[(uint16_t)(at + 0xe2)], L6_DS(L6CD_SCREEN_OFFSET), 0x1b0, 0xd8);
    }
    l6cd_capital(v, 0x198, 0xaa);
    picture_lines(v, 1);
}

/* Mode 1: the city's lines, then the buying buttons' captions (STRING 0x77 to 0x79). */
static void draw_buying(const L6cdView *v)
{
    l6cd_heading(v);
    city_lines(v);
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    for (int i = 0; i < 6; ++i) {
        uint32_t caption = W2C_CALL(w2c_l6Text)((int16_t)(0x77 + i / 2), (int16_t)(i % 2));
        W2C_CALL(w2c_l6TextAt)(l6cd_at(v, 0xfa8 + 4 * i), l6cd_at(v, 0xfaa + 4 * i), caption);
    }
}

static uint64_t layout_rect(const L6cdView *v, int address)
{
    uint64_t rect;
    memcpy(&rect, v->layout + (address - L6CD_LAYOUT), sizeof rect);
    return rect;
}

/* A picture part: the rectangle at one place of the layout, drawn at the point at another. */
static void layout_part(const L6cdView *v, int sprite, int16_t picture, int rect, int point)
{
    int16_t x = l6cd_at(v, rect), y = l6cd_at(v, rect + 2), w = l6cd_at(v, rect + 4), h = l6cd_at(v, rect + 6);
    if (sprite) W2C_CALL(w2c_l6Sprite)(picture, x, y, w, h, l6cd_at(v, point), l6cd_at(v, point + 2));
    else W2C_CALL(w2c_l6Part)(picture, x, y, w, h, l6cd_at(v, point), l6cd_at(v, point + 2));
}

/* Mode 4: a site's name, picture, kind and whether its tile is explored, then the four kinds of site. */
static void draw_site(const L6cdView *v)
{
    const uint8_t *site = v->scenario + L6CD_SITES + L6CD_SITE_BYTES * v->index;
    uint8_t *text = v->work + L6CD_TEXT;
    W2C_CALL(w2c_l6Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l6TextCentred)(0x1b0, 0x3e, L6_SCENARIO(L6CD_SITES + L6CD_SITE_BYTES * v->index + 4));
    uint64_t box = layout_rect(v, 0xedc), frame = layout_rect(v, 0xed4);
    W2C_CALL(w2c_l6Box)(&box, 4, 2);
    W2C_CALL(w2c_l6Pen)(0);
    W2C_CALL(w2c_l6Frame)(&frame);
    int16_t picture = site[0x18] == 1 ? 0 : (int16_t)(v->index % 5 + 1);
    layout_part(v, 0, 6, 0xee8 + 8 * picture, 0xee4);
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l6FormatText)(text, W2C_CALL(w2c_l6Text)(0x71, (int8_t)site[0x18]));
    W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xeb4), l6cd_at(v, 0xeb6), text);
    uint16_t at = (uint16_t)(l6_word(v->state, L6_CD_Y) * 0xe0 + l6_word(v->state, L6_CD_X) * 2);
    W2C_CALL(w2c_l6FormatText)(text, W2C_CALL(w2c_l6Text)(0x72, (v->tiles[(uint16_t)(at + 1)] & 0x40) != 0));
    W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xeb8), l6cd_at(v, 0xeba), text);
    uint64_t kinds = layout_rect(v, 0xf50);
    W2C_CALL(w2c_l6Pen)(2);
    W2C_CALL(w2c_l6Fill)(&kinds);
    W2C_CALL(w2c_l6Pen)(0);
    W2C_CALL(w2c_l6Frame)(&kinds);
    for (int16_t i = 0; i < 4; ++i) {
        layout_part(v, 1, 9, 0xf28 + 8 * i, 0xf58 + 4 * i);
        uint32_t kind = W2C_CALL(w2c_l6Text)(0x73, i);
        W2C_CALL(w2c_l6TextAt)(l6cd_at(v, 0xf68 + 4 * i), l6cd_at(v, 0xf6a + 4 * i), kind);
    }
    picture_lines(v, 2);
}

void w2c_drawCityDialog(int16_t whole, const uint8_t *menu_locked, const uint8_t *state, const uint8_t *layout,
    const uint8_t *scenario, const uint8_t *tiles, const uint8_t *armies, uint8_t *work)
{
    L6cdView v;
    v.state = state;
    v.layout = layout;
    v.scenario = scenario;
    v.tiles = tiles;
    v.armies = armies;
    v.work = work;
    v.index = l6_word(state, L6_CD_CITY);
    v.city = scenario + (uint16_t)(L6CD_CITIES + L6_CITY_BYTES * v.index);
    v.owner = l6cd_byte(&v, L6CD_OWNER);
    v.side = l6_word(scenario, L6CD_SIDE);
    W2C_CALL(w2c_l6MouseHide)();
    if (whole) {
        if (l6_word(menu_locked, 0)) W2C_CALL(w2c_l6RestoreRect)(0, 0, 0, 0x32);
        else W2C_CALL(w2c_l6DialogOpen)(2);
    }
    switch ((uint16_t)l6_word(state, L6_CD_MODE)) {
    case 0:
        draw_information(&v);
        break;
    case 1:
        draw_buying(&v);
        break;
    case 2:
        l6cd_production(&v);
        break;
    case 3:
        l6cd_vectoring(&v);
        break;
    case 4:
        draw_site(&v);
        break;
    default:
        break;
    }
    W2C_CALL(w2c_l6MouseShow)();
    memset(work, 0, L6CD_WORK);
}
