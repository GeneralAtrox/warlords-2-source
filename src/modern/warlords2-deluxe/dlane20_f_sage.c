#include "dlane20_f.h"

/* The sage dialog of Deluxe 2.2.4 (overlay segment a979, dialog 0x14). A hero at a sage is offered the unexplored
   sites near it: gold, allies and the items they hold. Choosing one reveals its site to the side, marks it on the
   strategic map and prints the sage's answer. The site records are 31 bytes at 0x811 in the game state: x, y,
   a 20-byte name, the kind (+24), the item (+25), a word that is set while the site holds something (+27) and a
   word with a bit for each side that has seen it (+29). */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x44cd, offset)

enum { DIALOG = 0x14, GAME_SEGMENT = 0x3ba8 };
enum { SIDE = 0x110, HIDDEN_MAP = 0x124, SITE_COUNT = 0x80f, SITES = 0x811, SITE_SIZE = 31 };
enum { SITE_X = 0, SITE_Y = 2, SITE_NAME = 4, SITE_KIND = 24, SITE_ITEM = 25, SITE_FULL = 27, SITE_SEEN = 29 };
enum { ITEMS = 0xce9, ITEM_SIZE = 29, NAME_SIZE = 32, LABEL_ALLIES = 5 };
enum { KIND_ITEM = 2, KIND_GOLD = 4, KIND_ALLIES = 5, CHOICE_GOLD = -1, CHOICE_ALLIES = -2 };
enum { NEAR = 0x23, FARTHEST = 10000, ROW = 0xe0, TILE_HIDDEN = 0x40 };
enum { TEXT_GROUP = 0x3f, TITLE_GROUP = 0x40, TITLES = 5, LINE_FIRST = 6, MARK_COLOR = 0x39 };
enum { TEXT_ITEM = 0, TEXT_TOLD = 1, TEXT_GOLD = 2, TEXT_ALLIES = 3, TEXT_FOUND = 7 };
enum { BUTTON_DONE = 1, BUTTON_TREASURE = 2, BUTTON_GOLD = 3, BUTTON_MAP = 4, BUTTON_UP = 0, BUTTON_OFF = 2 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_LONG = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_CLICK = 0xb, EVENT_HELP = 0x12, KEY_CAPTURE = 0xf1, RIGHT = 2 };
enum { MAP_LEFT = 20, MAP_WIDTH = 0x70, MAP_HEIGHT = 0x9c, CURSOR_POINTER = 1, PHASE_ON_TOP = 16 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static const uint8_t *site_at(const uint8_t *game, int16_t site)
{
    return game + (uint16_t)(SITES + SITE_SIZE * site);
}

/* The side to move's bit in a site's seen mask (sides 0..7). */
static uint16_t side_bit(const uint8_t *game)
{
    return (uint16_t)(1u << game[SIDE]);
}

/* A site the sage may name: holding something, unseen by the side to move, within reach of the sage. */
static int open_and_near(const uint8_t *site, const uint8_t *game, const int16_t *point)
{
    if (!rd16(site, SITE_FULL) || (rd16(site, SITE_SEEN) & side_bit(game)))
        return 0;
    return W2D_CALL(w2d_l20_f_distance)(rd16(site, SITE_X), rd16(site, SITE_Y), point[1], point[0]) < NEAR;
}

/* Treasure (2) needs a list, the map (4) the hidden-map option; gold (3) is always there. */
static void set_choice_buttons(const int16_t *count, const uint8_t *game)
{
    W2D_CALL(w2d_l20_f_setButton)(BUTTON_TREASURE, *count > 0 ? BUTTON_UP : BUTTON_OFF);
    W2D_CALL(w2d_l20_f_setButton)(BUTTON_GOLD, BUTTON_UP);
    W2D_CALL(w2d_l20_f_setButton)(BUTTON_MAP, rd16(game, HIDDEN_MAP) ? BUTTON_UP : BUTTON_OFF);
}

static void add_text(const int16_t *strings, int16_t line)
{
    W2D_CALL(w2d_l20_f_addLine)(W2D_CALL(w2d_l20_f_stringText)(*strings, TEXT_GROUP, line));
}

/* The nearest open site of a kind (0 when there is none). */
static int16_t nearest_site(uint8_t kind, const int16_t *point, const uint8_t *game)
{
    int16_t best = 0, least = FARTHEST;
    for (int16_t i = 0; i < rd16(game, SITE_COUNT); ++i) {
        const uint8_t *site = site_at(game, i);
        if (!open_and_near(site, game, point) || site[SITE_KIND] != kind)
            continue;
        const int16_t distance = W2D_CALL(w2d_l20_f_distance)(rd16(site, SITE_X), rd16(site, SITE_Y), point[1],
            point[0]);
        if (distance < least) {
            best = i;
            least = distance;
        }
    }
    return best;
}

/* The first site holding an item (the site count when none does). */
static int16_t item_site(int16_t item, const uint8_t *game)
{
    int16_t site = 0;
    while (site < rd16(game, SITE_COUNT) && site_at(game, site)[SITE_ITEM] != (uint8_t)item)
        ++site;
    return site;
}

/* The side sees the site: its record is sent, the maps are redrawn with it marked and the sage says where. */
static void reveal_site(int16_t index, const int16_t *strings, uint8_t *game, const int16_t *selected,
    uint8_t *text)
{
    uint8_t *site = game + (uint16_t)(SITES + SITE_SIZE * index);
    const uint16_t seen = (uint16_t)(rd16(site, SITE_SEEN) | side_bit(game));
    site[SITE_SEEN] = (uint8_t)seen;
    site[SITE_SEEN + 1] = (uint8_t)(seen >> 8);
    W2D_CALL(w2d_l20_f_sendRuin)(index);
    W2D_CALL(w2d_l20_f_siteSeen)(rd16(site, SITE_X), rd16(site, SITE_Y));
    W2D_CALL(w2d_l20_f_sideSites)(rd16(game, SIDE));
    W2D_CALL(w2d_l20_f_sideView)(rd16(game, SIDE));
    W2D_CALL(w2d_l20_f_smallMap)(0, 1, 0, 0);
    W2D_CALL(w2d_l20_f_format)(text, W2D_CALL(w2d_l20_f_stringText)(*strings, TEXT_GROUP, TEXT_FOUND),
        FAR(GAME_SEGMENT, SITES + SITE_SIZE * index + SITE_NAME));
    W2D_CALL(w2d_l20_f_addBuffer)(text);
    W2D_CALL(w2d_l20_f_ruinPoint)(index, MARK_COLOR);
    W2D_CALL(w2d_l20_f_ruinBox)(index, MARK_COLOR);
    W2D_CALL(w2d_l20_f_stratLine)(selected[0], selected[1], rd16(site, SITE_X), rd16(site, SITE_Y), MARK_COLOR);
    W2D_CALL(w2d_l20_f_centreMap)(selected[0], selected[1], 1);
    W2D_CALL(w2d_l20_f_showMap)(0, 0);
    W2D_CALL(w2d_l20_f_eraseButton)(BUTTON_GOLD);
    W2D_CALL(w2d_l20_f_eraseButton)(BUTTON_MAP);
    W2D_CALL(w2d_l20_f_eraseButton)(BUTTON_TREASURE);
    W2D_CALL(w2d_l20_f_setButton)(BUTTON_DONE, BUTTON_UP);
    W2D_CALL(w2d_l20_f_markButton)(BUTTON_DONE);
    W2D_CALL(w2d_l20_f_setImage)(1, 2);
}

/* 2.2.4 a979:1018: a choice from the sage's list (below 0: only the choice buttons again). */
void w2d_revealSageTreasure(int16_t choice, const int16_t *count, const int16_t *list, const int16_t *point,
    const int16_t *strings, uint8_t *game, const int16_t *selected, uint8_t *text, uint8_t *frame)
{
    if (choice < 0) {
        set_choice_buttons(count, game);
    } else {
        const int16_t entry = list[choice];
        int16_t site;
        if (entry == CHOICE_GOLD) {
            add_text(strings, TEXT_GOLD);
            add_text(strings, TEXT_TOLD);
            site = nearest_site(KIND_GOLD, point, game);
        } else if (entry == CHOICE_ALLIES) {
            add_text(strings, TEXT_ALLIES);
            add_text(strings, TEXT_TOLD);
            site = nearest_site(KIND_ALLIES, point, game);
        } else {
            W2D_CALL(w2d_l20_f_format)(frame, W2D_CALL(w2d_l20_f_stringText)(*strings, TEXT_GROUP, TEXT_ITEM),
                FAR(GAME_SEGMENT, ITEMS + ITEM_SIZE * entry));
            W2D_CALL(w2d_l20_f_addBuffer)(frame);
            add_text(strings, TEXT_TOLD);
            site = item_site(entry, game);
        }
        reveal_site(site, strings, game, selected, text);
    }
    W2D_CALL(w2d_l20_f_refresh)();
}

/* 2.2.4 a979:161d: opens the sage dialog on a site. */
void w2d_openSageDialog(int16_t site, const int16_t *strings, int16_t *lines, const int16_t *count,
    const uint8_t *game)
{
    W2D_CALL(w2d_l20_f_openDialog)(DIALOG, HANDLER(0x7a), HANDLER(0x7f), HANDLER(0x6b), HANDLER(0x70),
        HANDLER(0x75));
    for (int16_t i = 0; i < TITLES; ++i)
        W2D_CALL(w2d_l20_f_setStrv)((int16_t)(i + 1), W2D_CALL(w2d_l20_f_stringText)(*strings, TITLE_GROUP, i));
    *lines = 0;
    set_choice_buttons(count, game);
    W2D_CALL(w2d_l20_f_showSites)(0, 0, site);
    W2D_CALL(w2d_l20_f_showMap)(0, 0);
    W2D_CALL(w2d_l20_f_markButton)(BUTTON_TREASURE);
    W2D_CALL(w2d_l20_f_markButton)(BUTTON_GOLD);
    W2D_CALL(w2d_l20_f_markButton)(BUTTON_MAP);
    W2D_CALL(w2d_l20_f_refresh)();
}

/* 2.2.4 a979:1754: the next line of the sage's answer. */
void w2d_addSageLine(uint32_t text, int16_t *lines)
{
    W2D_CALL(w2d_l20_f_setStrv)((int16_t)(*lines + LINE_FIRST), text);
    ++*lines;
}

static int16_t add_entry(int16_t found, int16_t entry, int16_t *list, uint8_t *names, const uint8_t *label)
{
    list[found] = entry;
    W2D_CALL(w2d_l20_f_copyText)(names + NAME_SIZE * found, label);
    return (int16_t)(found + 1);
}

/* 2.2.4 a979:1772: the sage's list: gold and allies once each, then every item, of the open sites near the
   sage on squares the side can see. */
void w2d_findSageList(const uint8_t *game, const uint8_t *map, const int16_t *point, int16_t *count,
    int16_t *list, uint8_t *names, const uint8_t *labels)
{
    int16_t found = 0;
    int gold = 0, allies = 0;
    for (int16_t i = 0; i < rd16(game, SITE_COUNT); ++i) {
        const uint8_t *site = site_at(game, i);
        if (!rd16(site, SITE_FULL) || (rd16(site, SITE_SEEN) & side_bit(game)))
            continue;
        if (map[(uint16_t)(ROW * rd16(site, SITE_Y) + 2 * rd16(site, SITE_X) + 1)] & TILE_HIDDEN)
            continue;
        if (W2D_CALL(w2d_l20_f_distance)(rd16(site, SITE_X), rd16(site, SITE_Y), point[1], point[0]) >= NEAR)
            continue;
        if (site[SITE_KIND] == KIND_GOLD) {
            if (!gold) {
                gold = 1;
                found = add_entry(found, CHOICE_GOLD, list, names, labels);
            }
        } else if (site[SITE_KIND] == KIND_ALLIES) {
            if (!allies) {
                allies = 1;
                found = add_entry(found, CHOICE_ALLIES, list, names, labels + LABEL_ALLIES);
            }
        } else if (site[SITE_KIND] == KIND_ITEM) {
            const int16_t item = (int8_t)site[SITE_ITEM];
            list[found] = item;
            W2D_CALL(w2d_l20_f_copyFar)(names + NAME_SIZE * found, FAR(GAME_SEGMENT, ITEMS + ITEM_SIZE * item));
            ++found;
        }
    }
    *count = found;
}

/* 2.2.4 a979:1933. */
void w2d_sageLegal(void)
{
    W2D_CALL(w2d_l20_f_refresh)();
}

/* A map square from a click on the small map (two pixels a square, 20 pixels in). */
static int16_t map_square(int16_t at, int16_t limit)
{
    int16_t square = (int16_t)((int16_t)(at - MAP_LEFT) / 2);
    if (square < 0)
        square = 0;
    return square < limit ? square : limit;
}

/* 2.2.4 a979:193d: the capture key, the four buttons, a click on the small map (a right click is help) and
   help. Always 0. */
int16_t w2d_sageEvent(int16_t *event)
{
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] == KEY_CAPTURE)
            W2D_CALL(w2d_l20_f_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (event[EVENT_MESSAGE] == BUTTON_DONE)
            W2D_CALL(w2d_l20_f_done)();
        else if (event[EVENT_MESSAGE] == BUTTON_TREASURE)
            W2D_CALL(w2d_l20_f_treasure)();
        else if (event[EVENT_MESSAGE] == BUTTON_GOLD)
            W2D_CALL(w2d_l20_f_gold)();
        else if (event[EVENT_MESSAGE] == BUTTON_MAP)
            W2D_CALL(w2d_l20_f_mapChoice)();
        break;
    case EVENT_CLICK:
        if (event[EVENT_LONG] == RIGHT && event[EVENT_LONG + 1] == 0) {
            event[EVENT_TYPE] = EVENT_HELP;
            return w2d_sageEvent(event);
        }
        W2D_CALL(w2d_l20_f_pickSquare)(map_square(event[EVENT_X], MAP_WIDTH), map_square(event[EVENT_Y],
            MAP_HEIGHT));
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l20_f_viewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 a979:1a80. */
void w2d_sageCursor(void)
{
    W2D_CALL(w2d_l20_f_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 a979:1a8d: a view notice on phase 16 (16-entry jump table at a979:1ab1, the other phases do nothing). */
void w2d_sagePrePost(int16_t phase)
{
    if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l20_f_notifyView)();
}

/* 2.2.4 a979:1ad1: the draw handler is empty. */
void w2d_sageDraw(void)
{
}
