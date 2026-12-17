#include "dlane24_strat.h"

/* What is drawn on the strategic map: ruins and other sites, the cities' owners now and in an earlier turn, and the
   armies (Deluxe 2.2.4, segment b21f). */

enum { SITE_COUNT = 0x80f, SITE = 0x811, SITE_SIZE = 0x1f, SITE_Y = 2, SITE_KIND = 0x18, SITE_DONE = 0x1b, SITE_KNOWN = 0x1d };
enum { MAP_SITE = 0x40, MAP_MARK = 0x10 };
enum { ICON_RUIN = 0, ICON_SITE = 1, ICON_TEMPLE = 2, ICON_DONE = 3 };
enum { NO_OWNER = 0xf, OWNER_NONE = 0xff, SIDE_NEUTRAL = 8, SHIELD_DOT = 7, RECT_MARGIN = 8 };
enum { ARMY_COUNT = 0x181, ARMY_SIZE = 0x16, ARMY_Y = 2, ARMY_TYPE = 4, ARMY_SIDE = 5 };

/* 2.2.4 b21f:08ae: the map with every site the viewer knows of; chosen gets a white box. icons is ds:0x0f66. */
void w2d_drawStrategicSites(int16_t chosen, const int16_t *viewer, const uint8_t *icons, const uint8_t *game,
    const uint8_t *map)
{
    W2D_CALL(w2d_l24_resetStrat)();
    for (int16_t i = 0; i < l24_rd16(game, SITE_COUNT); ++i) {
        const uint8_t *const site = game + SITE + i * SITE_SIZE;
        const int16_t x = l24_rd16(site, 0), y = l24_rd16(site, SITE_Y);
        if (l24_rd16(game, L24_HIDDEN_MAP) && !W2D_CALL(w2d_l24_seenArea)(x, y, 1, 1))
            continue;
        if ((l24_rd16(site, SITE_KNOWN) & 1 << *viewer) == 0)
            continue;
        int16_t icon = ICON_RUIN;
        if (site[SITE_KIND] == 1)
            icon = ICON_TEMPLE;
        else if (map[l24_square(x, y) + 1] & MAP_SITE)
            icon = ICON_SITE;
        else if (l24_rd16(site, SITE_DONE))
            icon = ICON_DONE;
        const int16_t left = (int16_t)(x * 2 - 1), top = (int16_t)(y * 2 - 1);
        l24_stratIcon(1, icons + icon * 8, left, top);
        if (i == chosen)
            l24_stratBox(top, left, top, (int16_t)(left + 0xb), (int16_t)(top + 9));
    }
}

/* 2.2.4 b21f:1230: every city's owner as a small shield; a razed city has none. Cities are left out that the viewer
   has not seen or, when the map is hidden, that lie outside rect (its far address is area, 0 for the whole map). chosen
   gets a white box. */
void w2d_drawStrategicCityOwners(uint32_t area, int16_t chosen, const uint8_t *rect, const int16_t *viewer,
    const uint8_t *show_all, const uint8_t *game, const uint8_t *map)
{
    if (l24_rd16(game, L24_HIDDEN_MAP) && l24_unwatched(game, *viewer) && *show_all == 0)
        return;
    for (int16_t i = 0; i < l24_rd16(game, L24_CITY_COUNT); ++i) {
        const int16_t cx = l24_city(game, i, 0), cy = l24_city(game, i, L24_CITY_Y);
        if (l24_rd16(game, L24_HIDDEN_MAP)) {
            if (area) {
                const int16_t left = (int16_t)(l24_rd16(rect, 0) - RECT_MARGIN), top = (int16_t)(l24_rd16(rect, 2) - RECT_MARGIN);
                const int16_t w = (int16_t)(l24_rd16(rect, 4) + 0xc), h = (int16_t)(l24_rd16(rect, 6) + 0xc);
                if (cx * 2 < left || cx * 2 > left + w - 1 || cy * 2 < top || cy * 2 > top + h - 1)
                    continue;
            }
            if (!W2D_CALL(w2d_l24_seenArea)(cx, cy, 2, 2))
                continue;
        }
        const int16_t x = (int16_t)(cx * 2 - 1), y = (int16_t)(cy * 2 - 1);
        if (l24_terrain(game, map, cx, cy) == L24_TERRAIN_CITY && l24_cityByte(game, i, L24_CITY_OWNER) >= 0)
            l24_stratShield(l24_cityByte(game, i, L24_CITY_OWNER), 0, x, y);
        if (i == chosen)
            l24_stratBox(y, (int16_t)(x - 1), (int16_t)(y - 1), (int16_t)(x + 9), (int16_t)(y + 9));
    }
}

/* 2.2.4 b21f:164e: the cities' owners of an earlier turn, from a list of sides in the EMS block history. A city that
   was razed or not there (0xff) has a shield that is crossed out. */
void w2d_drawStrategicCityOwnersTurn(const uint8_t *owners, const int16_t *viewer, const int16_t *history,
    const uint8_t *game)
{
    if (l24_rd16(game, L24_HIDDEN_MAP) && l24_unwatched(game, *viewer))
        return;
    for (int16_t i = 0; i < l24_rd16(game, L24_CITY_COUNT); ++i) {
        const int16_t cx = l24_city(game, i, 0), cy = l24_city(game, i, L24_CITY_Y);
        if (l24_rd16(game, L24_HIDDEN_MAP) && !W2D_CALL(w2d_l24_seenArea)(cx, cy, 2, 2))
            continue;
        const int16_t x = (int16_t)(cx * 2 - 1), y = (int16_t)(cy * 2 - 1);
        W2D_CALL(w2d_l24_map)(*history);
        const int16_t side = (int16_t)(owners[i] == OWNER_NONE ? -1 : (int8_t)owners[i]);
        if (side >= 0) {
            l24_stratShield(side, 0, x, y);
            continue;
        }
        l24_stratShield(NO_OWNER, 0, x, y);
        W2D_CALL(w2d_l24_setColor)(1);
        for (int16_t k = 0; k < L24_STRIPS; ++k) {
            if (!l24_inStrip(k, y))
                continue;
            l24_stratLine(k, (int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(x + 6), (int16_t)(y + 6));
            l24_stratLine(k, (int16_t)(x + 1), (int16_t)(y + 7), (int16_t)(x + 6), (int16_t)(y + 1));
        }
    }
}

/* 2.2.4 b21f:18e7: a dot for every army the viewer sees: of one side (or all, side below 0) and one type (or all, type
   below 0); skip_own leaves out the viewer's, skip_cities those in cities. A square gets one dot, for which the map's
   mark bit is used, unless a type is asked for. */
void w2d_drawStrategicArmies(int16_t side, int16_t type, int16_t skip_own, int16_t skip_cities, const int16_t *viewer,
    const uint8_t *game, uint8_t *map, const uint8_t *armies)
{
    if (l24_rd16(game, L24_HIDDEN_MAP) && l24_unwatched(game, *viewer))
        return;
    for (int16_t x = 0; x < L24_MAP_W; ++x) {
        for (int16_t y = 0; y < L24_MAP_H; ++y)
            map[l24_square(x, y) + 1] &= (uint8_t)~MAP_MARK;
    }
    for (int16_t i = 0; i < l24_rd16(game, ARMY_COUNT); ++i) {
        const uint8_t *const army = armies + i * ARMY_SIZE;
        const int16_t ax = l24_rd16(army, 0), ay = l24_rd16(army, ARMY_Y);
        if (ax < 0 || ay < 0)
            continue;
        uint8_t *const mark = map + l24_square(ax, ay) + 1;
        if ((*mark & MAP_MARK) && type < 0)
            continue;
        *mark |= MAP_MARK;
        if (l24_rd16(game, L24_HIDDEN_MAP) && !W2D_CALL(w2d_l24_seenArea)(ax, ay, 1, 1))
            continue;
        if ((uint8_t)skip_cities && l24_terrain(game, map, ax, ay) == L24_TERRAIN_CITY)
            continue;
        const int16_t owner = (int8_t)army[ARMY_SIDE];
        const int16_t shown = (int16_t)(owner == NO_OWNER ? SIDE_NEUTRAL : owner);
        if (((uint8_t)skip_own && shown == *viewer) || (side >= 0 && owner != side))
            continue;
        if (type >= 0 && (int8_t)army[ARMY_TYPE] != type)
            continue;
        const int16_t px = (int16_t)(ax * 2 - 1), py = (int16_t)(ay * 2 - 1);
        l24_stratShield(shown, SHIELD_DOT, px < 0 ? 0 : px, py < 0 ? 0 : py);
    }
}
