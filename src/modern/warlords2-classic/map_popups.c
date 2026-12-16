#include "map_popups.h"
#include "lane7_calls.h"
#include "popup_box.h"
#include <string.h>

enum { LEFT_BUTTON = 1, RIGHT_BUTTON = 2, MAP_ROW = 0xe0, SEEN_ROW = 0x70, SEEN_MASK = 0x1f, TERRAIN_CLASS = 0x710 };
enum { CLASS_SIGNPOST = 9, CLASS_CITY = 10, CLASS_SITE = 11, SHOW_ALL = 0x12a, CITY_OWNER = 0x1592, CITY_BYTES = 65 };
/* A square's second byte: whose armies stand there, that some do, that they hide, and a port. */
enum { TILE_SIDE = 0xf, TILE_ARMIES = 0x10, TILE_HIDDEN = 0x20, TILE_PORT = 0x80 };
enum { PICTURE_SIGNPOST = 0x24, PICTURE_PLAIN = 0x1d, RECT_BYTES = 8 };
enum { FIRST_TEXT = 0x18, SECOND_TEXT = 0x4a, SIGNPOST_WORK = 0x7c };
enum { BOX_WIDTH = 256, BOX_HEIGHT = 75, SCREEN_WIDTH = 640, SCREEN_HEIGHT = 478, VIEW_Y = 0x175, VIEW_X = 0x177, TILE = 40 };
#define PORT_HEADING 0x31251058u
#define PORT_TEXT 0x3125105du

static void city_dialog(int16_t page, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l7OpenCity)(page, x, y);
}

static void pan_map(uint8_t *panning, uint8_t *point)
{
    W2C_CALL(w2c_l4MouseAt)(point);
    W2C_CALL(w2c_l7PanMap)(l4_word(point, 0), l4_word(point, 2));
    l4_put(point, 0, 0);
    l4_put(point, 2, 0);
    l4_put(panning, 0, 1);
}

static int own_city(int16_t city, const uint8_t *scenario)
{
    return (int8_t)scenario[CITY_OWNER + CITY_BYTES * city] == l4_word(scenario, SCN_SIDE);
}

/* The pointer's shape says what the click does. */
static void left_click(int16_t shape, int16_t x, int16_t y, const uint8_t *scenario, uint8_t *panning, uint8_t *point)
{
    switch (shape) {
    case 2: case 6: W2C_CALL(w2c_l7MoveSelection)(0, 0); break;
    case 3: city_dialog(own_city(W2C_CALL(w2c_l7CityAt)(x, y), scenario) ? 2 : 0, x, y); break;
    case 4: pan_map(panning, point); break;
    case 5: W2C_CALL(w2c_l7TacticalClick)(0); break;
    case 7: city_dialog(W2C_CALL(w2c_l7CityAt)(x, y) < 0 ? 4 : 0, x, y); break;
    case 8: case 10: W2C_CALL(w2c_l7AttackLand)(x, y); break;
    case 9: W2C_CALL(w2c_l7MilitaryAdvice)(x, y); break;
    case 11: W2C_CALL(w2c_l7SetDestination)(1, 1); break;
    default: break;
    }
}

static void two_texts(int16_t headings, int16_t heading, int16_t texts, int16_t text)
{
    uint32_t second = W2C_CALL(w2c_l4Text)(texts, text);
    uint32_t first = W2C_CALL(w2c_l4Text)(headings, heading);
    W2C_CALL(w2c_l7TwoLines)(first, second);
}

static void city_or_site(int16_t x, int16_t y, int16_t class)
{
    int16_t city = -1;
    if (class == CLASS_SITE) city = W2C_CALL(w2c_l7CityAt)(x, y);
    W2C_CALL(w2c_l7OpenPopup)(x, y, 1);
    if (class == CLASS_CITY) city = W2C_CALL(w2c_l7CityAt)(x, y);
    if (class == CLASS_CITY || city >= 0) W2C_CALL(w2c_l7CityPopup)(city);
    else W2C_CALL(w2c_l7SitePopup)(W2C_CALL(w2c_l4SiteAt)(x, y));
}

/* What stands there: armies that may be seen, a city, a ruin or temple, a signpost, or the land itself. */
static void tell(int16_t x, int16_t y, uint8_t tile, int16_t class, const uint8_t *scenario)
{
    int own = l4_word(scenario, SCN_SIDE) == (tile & TILE_SIDE), hidden = tile & TILE_HIDDEN;
    if (tile & TILE_ARMIES && (l4_word(scenario, SHOW_ALL) || own || hidden)) {
        W2C_CALL(w2c_l7OpenPopup)(x, y, 1);
        if (hidden && !own) two_texts(0x82, 0, 0x82, 1);
        else W2C_CALL(w2c_l7StackPopup)(x, y);
    } else if (class == CLASS_CITY || class == CLASS_SITE) {
        city_or_site(x, y, class);
    } else if (class == CLASS_SIGNPOST) {
        W2C_CALL(w2c_l7SignpostPopup)(x, y);
    } else {
        W2C_CALL(w2c_l7OpenPopup)(x, y, 1);
        if (tile & TILE_PORT) W2C_CALL(w2c_l7TwoLines)(PORT_HEADING, PORT_TEXT);
        else two_texts(0x80, class, 0x81, class);
    }
}

void w2c_clickTacticalSquare(int16_t x, int16_t y, int16_t button, const uint8_t *map, const uint8_t *scenario,
    const uint8_t *seen, uint8_t *popup_open, uint8_t *panning, uint8_t *work)
{
    const uint8_t *tile = map + MAP_ROW * y + 2 * x;
    int16_t class = seen[SEEN_ROW * y + x] & SEEN_MASK ? 0 : (int8_t)scenario[TERRAIN_CLASS + tile[0]];
    int16_t shape = W2C_CALL(w2c_l4PointerShape)();
    if (button == LEFT_BUTTON) left_click(shape, x, y, scenario, panning, work);
    if (button != RIGHT_BUTTON || l4_word(popup_open, 0)) return;
    if (!W2C_CALL(w2c_l7TileVisible)(1, x, y)) return;
    tell(x, y, tile[1], class, scenario);
    l4_put(popup_open, 0, 1);
}

static int open_box(int16_t x, int16_t y, int16_t on_map, uint8_t *popup, uint8_t *work)
{
    W2C_CALL(w2c_l7MeasurePopup)(work, work + RECT_BYTES, work + 2 * RECT_BYTES, x, y, on_map);
    return w2c_popupCover(popup, work);
}

void w2c_openSignpostPopup(int16_t x, int16_t y, uint8_t *popup, const uint8_t *layout, uint8_t *work)
{
    uint8_t *first = work + FIRST_TEXT, *second = work + SECOND_TEXT;
    if (open_box(x, y, 1, popup, work)) {
        w2c_popupBackground(popup, layout + POPUP_SMALL, PICTURE_SIGNPOST);
        W2C_CALL(w2c_l7Signpost)(x, y, first, second);
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentredOwn)(w2c_popupMiddle(popup), l4_word(popup, POPUP_Y) + 11, first);
        W2C_CALL(w2c_l4TextCentredOwn)(w2c_popupMiddle(popup), l4_word(popup, POPUP_Y) + 35, second);
    }
    memset(work, 0, SIGNPOST_WORK);
}

void w2c_openFloatingPopupBox(int16_t x, int16_t y, int16_t on_map, uint8_t *popup, const uint8_t *layout, uint8_t *work)
{
    if (open_box(x, y, on_map, popup, work)) w2c_popupBackground(popup, layout + POPUP_SMALL, PICTURE_PLAIN);
    memset(work, 0, 3 * RECT_BYTES);
}

static void inset(uint8_t *rectangle, int16_t x, int16_t y, int16_t by)
{
    l4_put(rectangle, 0, x - BOX_WIDTH / 2 + by);
    l4_put(rectangle, 2, y - BOX_HEIGHT / 2 + by);
    l4_put(rectangle, 4, BOX_WIDTH - 2 * by);
    l4_put(rectangle, 6, BOX_HEIGHT - 2 * by);
}

static int16_t between(int16_t value, int16_t low, int16_t high)
{
    return value < low ? low : value > high ? high : value;
}

void w2c_measureFloatingPopupBox(uint8_t *box, uint8_t *inside, uint8_t *text, int16_t x, int16_t y, int16_t on_map,
    const uint8_t *scenario)
{
    if (on_map) {
        x = (int16_t)((x - l4_word(scenario, VIEW_X)) * TILE + 36);
        y = (int16_t)((y - l4_word(scenario, VIEW_Y)) * TILE + 50);
    }
    x = between((int16_t)((int16_t)(x + 4) >> 3 << 3), BOX_WIDTH / 2, SCREEN_WIDTH - BOX_WIDTH / 2);
    y = between(y, BOX_HEIGHT / 2, SCREEN_HEIGHT - BOX_HEIGHT / 2);
    inset(inside, x, y, 1);
    inset(box, x, y, 0);
    inset(text, x, y, 5);
}
