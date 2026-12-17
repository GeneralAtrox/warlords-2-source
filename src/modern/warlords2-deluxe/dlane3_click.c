#include <string.h>

#include "dlane3_calls.h"
#include "dlane3_click.h"
#include "dlane3_info.h"
#include "dlane3_popup.h"

enum { LEFT_BUTTON = 1, TERRAIN_SIGN = 9, TERRAIN_CITY = 10, TERRAIN_SITE = 11, ON_MAP = 1 };

/* The two lines of a string group, in a popup. */
static void show_group(int16_t file, int16_t group, int16_t line)
{
    uint32_t below = W2D_CALL(w2d_l3_text)(file, group, (int16_t)(line + 1));
    w2d_drawTwoLineInfoPopup(W2D_CALL(w2d_l3_text)(file, group, line), below);
}

static void left_click(int16_t x, int16_t y, uint8_t shown, int16_t what, const uint8_t *state, int16_t side)
{
    int16_t city;
    switch (what) {
    case 3:
    case 7:
    case 12:
        W2D_CALL(w2d_l3_moveTo)(1, 1, x, y);
        break;
    case 4:
        city = W2D_CALL(w2d_l3_getCityAt)(x, y);
        W2D_CALL(w2d_l3_openCityDialog)((int8_t)state[0x1592 + 65 * city] == side ? 2 : 0, x, y);
        break;
    case 5:
        W2D_CALL(w2d_l3_selectGroup)(x, y);
        break;
    case 6:
        W2D_CALL(w2d_l3_selectStack)(x, y, 0);
        if (shown) W2D_CALL(w2d_l3_showGroup)();
        break;
    case 8:
        W2D_CALL(w2d_l3_openCityDialog)(W2D_CALL(w2d_l3_getCityAt)(x, y) >= 0 ? 0 : 4, x, y);
        break;
    case 9:
    case 11:
        W2D_CALL(w2d_l3_visitSite)(x, y);
        break;
    case 10:
        W2D_CALL(w2d_l3_searchRuin)(x, y);
        break;
    default:  /* 1 and 2: nothing to do */
        break;
    }
}

/* What the ground is called, or that it is a port. */
static void show_terrain(int16_t kind, int port, uint8_t *work)
{
    if (port) {
        w2d_drawTwoLineInfoPopup(L3_DS(0xa64), L3_DS(0xa69));  /* Port, A way for armies to put to sea */
        return;
    }
    W2D_CALL(w2d_l3_terrainText)(kind, work, work + 50);
    W2D_CALL(w2d_l3_setTextOwn)(1, work);
    W2D_CALL(w2d_l3_setTextOwn)(2, work + 50);
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_clickTacticalSquare(int16_t x, int16_t y, const uint8_t *event, uint8_t shown, uint8_t *popup,
    const uint8_t *state, const uint8_t *tiles, const uint8_t *roads, const uint8_t *list, const uint8_t *armies,
    const uint8_t *view, const uint8_t *side, const uint8_t *files, uint8_t *work)
{
    const uint8_t *tile = tiles + 224 * y + 2 * x;
    int flags = tile[1], mine = (flags & 15) == l3_word(side, 0), fortified = flags & 0x20;
    int16_t kind = roads[112 * y + x] & 0x1f ? 0 : (int8_t)state[0x710 + tile[0]], city;
    int16_t what = W2D_CALL(w2d_l3_clickKind)(x, y, 1);
    if (l3_word(event, 6) == LEFT_BUTTON && l3_word(event, 8) == 0) {
        left_click(x, y, shown, what, state, l3_word(side, 0));
        return;
    }
    if (!W2D_CALL(w2d_l3_visible)(1, x, y)) return;
    int stack = flags & 0x10 && (l3_word(state, 0x12a) || mine || fortified);
    if (!stack && kind == TERRAIN_SIGN) {
        w2d_openSignpostPopup(x, y, popup, state, view, work);
        return;
    }
    city = !stack && kind == TERRAIN_SITE ? W2D_CALL(w2d_l3_getCityAt)(x, y) : -1;
    w2d_openFloatingPopupBox(x, y, ON_MAP, popup, state, view);
    if (stack && fortified && !mine) show_group(l3_word(files, 0), 0x83, 0);
    else if (stack) w2d_openTileStackPopup(x, y, popup, list, armies, state);
    else if (kind == TERRAIN_CITY) w2d_drawCityTilePopup(W2D_CALL(w2d_l3_getCityAt)(x, y), popup, state, tiles, work);
    else if (city >= 0) w2d_drawCityTilePopup(city, popup, state, tiles, work);  /* a razed city */
    else if (kind == TERRAIN_SITE) w2d_drawSiteTilePopup(W2D_CALL(w2d_l3_getRuinAt)(x, y), state, tiles);
    else show_terrain(kind, flags & 0x80, work);
    memset(work, 0, 100);
}
