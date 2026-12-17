#include <string.h>

#include "dlane3_citytext.h"
#include "dlane3_draw.h"
#include "dlane3_draw_local.h"

enum { CITY_MODE = 0, HISTORY_MODE = 1, PRODUCTION_MODE = 2, VECTORING_MODE = 3, SITE_MODE = 4 };
enum { STANDING = 10, NEUTRAL = 15, SITE = 0x811, SITE_SIZE = 31, WORK = 320, CITY_TEXTS = 1, SITE_TEXTS = 2 };
#define CITY_HANDLER(offset) (0x434c0000u | (offset))

uint32_t w2d_cityDialogString(const CityView *v, int16_t group, int16_t line)
{
    return W2D_CALL(w2d_l3_text)(l3_word(v->files, 0), group, line);
}

/* Puts the background back where an army goes, and draws it. */
void w2d_cityDialogArmy(int16_t type, int16_t side, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l3_restoreArea)(x, y, (int16_t)(x + 32), (int16_t)(y + 30));
    W2D_CALL(w2d_l3_army)(type, side, 0, x, y, 0, 0, 0, 0, 1, 0, 0);
}

/* The big shield of the side whose capital the city is. */
void w2d_cityDialogCapital(const CityView *v, int16_t x, int16_t y)
{
    for (int16_t side = 0; side < 8; side++)
        if (memcmp(v->state + 0x193 + 20 * side, v->city, 4) == 0) {
            W2D_CALL(w2d_l3_shield)(side, 6, 0, x, y);
            return;
        }
}

/* The dialog's window, and on the site page the key to the map. */
static void open_dialog(const CityView *v, int16_t mode)
{
    static const int16_t mark[4][2] = {{0, 0x105}, {0x70, 0x175}, {12, 0x105}, {0x7c, 0x175}};
    W2D_CALL(w2d_l3_openDialog)(9, CITY_HANDLER(0x8e), CITY_HANDLER(0x93), CITY_HANDLER(0x7f), CITY_HANDLER(0x84),
        CITY_HANDLER(0x89));
    W2D_CALL(w2d_l3_notifyView)();
    if (mode != SITE_MODE) return;
    W2D_CALL(w2d_l3_penColour)(0x28);
    W2D_CALL(w2d_l3_fillBox)(0xfd, 0x8c, 0x1ec, 0xbb);
    W2D_CALL(w2d_l3_penColour)(1);
    W2D_CALL(w2d_l3_box)(0xfd, 0x8c, 0x1ec, 0xbb);
    for (int16_t k = 0; k < 4; k++) {
        W2D_CALL(w2d_l3_part)(0x6f, mark[k][0], 30, 12, 10, mark[k][1], k < 2 ? 0x94 : 0xa8);
        W2D_CALL(w2d_l3_textAt)(3, k % 2 ? 0x185 : 0x115, k / 2 ? 0xa5 : 0x91, w2d_cityDialogString(v, 0x74, k), 0x7f,
            0x23, 0x28, 0x20, 0);
    }
}

static const uint8_t *city_tile(const CityView *v)
{
    return v->tiles + 224 * l3_word(v->city, 2) + 2 * l3_word(v->city, 0);
}

static int city_stands(const CityView *v)
{
    return v->state[0x710 + city_tile(v)[0]] == STANDING;
}

static void say_number(const CityView *v, int16_t line, int16_t string, int16_t value)
{
    W2D_CALL(w2d_l3_formatNumber)(v->line, w2d_cityDialogString(v, 0x75, string), value);
    W2D_CALL(w2d_l3_setTextOwn)(line, v->line);
}

/* The city's name and shields, and three lines: its income, its defence and whose it is. */
static void draw_head(const CityView *v, int16_t line)
{
    int16_t owner = (int8_t)v->city[OWNER];
    int stands = city_stands(v);
    W2D_CALL(w2d_l3_setText)(1, L3_STATE(CITY + 4 + CITY_SIZE * v->shown));
    W2D_CALL(w2d_l3_shield)(owner, 3, 0, 0xfd, 0x37);
    W2D_CALL(w2d_l3_shield)(owner, 3, 0, 0x1c5, 0x37);
    say_number(v, line, 0, stands ? l3_word(v->city, 42) : 0);
    say_number(v, (int16_t)(line + 1), 1, stands ? (int8_t)v->city[20] : 0);
    if (!stands) W2D_CALL(w2d_l3_copyText)(v->line, w2d_cityDialogString(v, 0x75, 2));
    else if (owner == NEUTRAL) W2D_CALL(w2d_l3_copyText)(v->line, w2d_cityDialogString(v, 0x75, 3));
    else W2D_CALL(w2d_l3_formatText)(v->line, w2d_cityDialogString(v, 0x75, 4), L3_STATE(20 * owner));
    W2D_CALL(w2d_l3_setTextOwn)((int16_t)(line + 2), v->line);
}

/* A picture of the ground the city stands on, four squares of it. */
static void draw_ground(const CityView *v)
{
    const uint8_t *tile = city_tile(v);
    W2D_CALL(w2d_l3_penColour)(1);
    W2D_CALL(w2d_l3_sunkBox)(0xfc, 0x81, 0x1ed, 0xd8, 0x23, 0x28);
    W2D_CALL(w2d_l3_part)(0xbc, 0, 0, 0xf0, 0x56, 0xfd, 0x82);
    W2D_CALL(w2d_l3_drawTile)(tile[0], 0, 0x14d, 0x88);
    W2D_CALL(w2d_l3_drawTile)(tile[224], 0, 0x14d, 0xb0);
    W2D_CALL(w2d_l3_drawTile)(tile[2], 0, 0x175, 0x88);
    W2D_CALL(w2d_l3_drawTile)(tile[226], 0, 0x175, 0xb0);
}

/* The city, with what it can make when the side may know it. */
static void draw_city(const CityView *v)
{
    int16_t owner = (int8_t)v->city[OWNER];
    draw_head(v, 7);
    if (city_stands(v) && (l3_word(v->state, 0x132) == 0 || owner == v->me)) {
        W2D_CALL(w2d_l3_restoreArea)(0xfc, 0x81, 0x1ed, 0xd8);
        for (int k = 0; k < 4; k++)
            w2d_cityDialogArmy((int8_t)v->city[SLOT_TYPE + k], owner, (int16_t)(0x111 + 56 * k), 0x9b);
        W2D_CALL(w2d_l3_restoreArea)(0x160, 0x82, 0x180, 0x98);
    } else {
        draw_ground(v);
    }
    w2d_cityDialogCapital(v, 0x160, 0x82);
}

static void draw_history(const CityView *v)
{
    draw_head(v, 13);
    for (int16_t k = 0; k < 6; k++)
        W2D_CALL(w2d_l3_setText)((int16_t)(16 + k), w2d_cityDialogString(v, (int16_t)(0x78 + k / 2), k % 2));
}

/* A site: its picture, what kind it is and whether it was explored. */
static void draw_site(const CityView *v)
{
    const uint8_t *site = v->state + SITE + SITE_SIZE * v->shown;
    const uint8_t *tile = v->tiles + 224 * l3_word(v->dialog, 10) + 2 * l3_word(v->dialog, 8);
    int picture = site[24] == 1 ? 0 : v->shown % 5 + 1;
    W2D_CALL(w2d_l3_setText)(1, L3_STATE(SITE + 4 + SITE_SIZE * v->shown));
    W2D_CALL(w2d_l3_sunkBox)(0x10d, 0x3f, 0x16e, 0x7f, 0x23, 0x28);
    W2D_CALL(w2d_l3_part)(0xab, (int16_t)(picture % 3 * 96), (int16_t)(picture / 3 * 63), 96, 63, 0x10e, 0x40);
    W2D_CALL(w2d_l3_formatPlain)(v->line, w2d_cityDialogString(v, 0x72, (int8_t)site[24]));
    W2D_CALL(w2d_l3_setTextOwn)(2, v->line);
    W2D_CALL(w2d_l3_formatPlain)(v->line, w2d_cityDialogString(v, 0x73, tile[1] >> 6 & 1));
    W2D_CALL(w2d_l3_setTextOwn)(3, v->line);
}

void w2d_drawCityDialog(uint8_t first, const uint8_t *dialog, const uint8_t *opened, const uint8_t *state,
    const uint8_t *tiles, const uint8_t *armies, const uint8_t *side, const uint8_t *files, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *loaded, uint8_t **texts, uint8_t *made, uint8_t *work)
{
    int16_t mode = l3_word(dialog, 0), shown = l3_word(dialog, 6);
    CityView view = {dialog, state, tiles, armies, files, abilities, ability_rects, state + CITY + CITY_SIZE * shown,
        shown, l3_word(side, 0), work, work + LINE};
    uint8_t *about = view.other;
    if (first && l3_word(opened, 0) == 0) open_dialog(&view, mode);
    switch (mode) {
    case CITY_MODE: draw_city(&view); break;
    case HISTORY_MODE: draw_history(&view); break;
    case PRODUCTION_MODE: w2d_drawCityProduction(&view); break;
    case VECTORING_MODE: w2d_drawCityVectoring(&view); break;
    case SITE_MODE: draw_site(&view); break;
    default: break;
    }
    if (mode == CITY_MODE || mode == SITE_MODE) {
        w2d_findCityText(mode == CITY_MODE ? CITY_TEXTS : SITE_TEXTS, shown, about, about + 40, about + 80, loaded, texts,
            made, files, about + OTHER);
        for (int16_t k = 0; k < 3; k++)
            W2D_CALL(w2d_l3_setTextOwn)((int16_t)(k + (mode == CITY_MODE ? 10 : 4)), about + 40 * k);
    }
    memset(work, 0, WORK);
}
