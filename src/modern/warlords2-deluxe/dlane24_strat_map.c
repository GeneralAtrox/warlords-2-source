#include "dlane24_strat.h"

/* The strategic map's own pictures: made from the land and the unseen mask, put on the screen, and kept up to date
   while the hidden map is uncovered (Deluxe 2.2.4, segment b21f). */

enum { INFO = 0x26, INFO_W = 0x18, INFO_H = 0x1a, INFO_HANDLE = 0x1e, FROM = 0, TO = 1 };
enum { AREA_X = 0, AREA_Y = 2, AREA_W = 4, AREA_H = 6, SMALL = 10, SMALL_X = 0xd5, SMALL_Y = 0x12d };
enum { SQUARE_SEEN = 0x20 };

static int16_t info_of(const uint8_t *infos, int16_t k, int16_t field)
{
    return l24_rd16(infos, (uint32_t)(k * INFO + field));
}

/* Copies a square of a land or mask picture to the shown one, at the same place. */
static void copy_square(int16_t picture, int16_t shown, int16_t x, int16_t y, int masked, uint8_t *from, uint8_t *to)
{
    W2D_CALL(w2d_l24_pictureInfo)(picture, from);
    W2D_CALL(w2d_l24_pictureInfo)(shown, to);
    W2D_CALL(w2d_l24_mapPair)(l24_rd16(from, INFO_HANDLE), l24_rd16(to, INFO_HANDLE));
    const uint32_t source = W2D_CALL(w2d_l24_firstBits)(l24_rd16(from, INFO_HANDLE));
    const uint32_t target = W2D_CALL(w2d_l24_secondBits)(l24_rd16(to, INFO_HANDLE));
    if (masked)
        W2D_CALL(w2d_l24_maskRect)(source, x, y, SMALL, SMALL, target, x, y, l24_rd16(from, INFO_W), l24_rd16(to, INFO_W));
    else
        W2D_CALL(w2d_l24_copyRect)(source, x, y, SMALL, SMALL, target, x, y, l24_rd16(from, INFO_W), l24_rd16(to, INFO_W));
}

/* 2.2.4 b21f:0000: draws the map anew and puts it on the screen. cities also draws the cities' owners, unless they
   are there already and again is 0. area is the far address of the changed part in map squares (0 for all), rect what
   it points to; a part of at most 10 by 10 is drawn into the pictures only. Nothing is shown while another side's
   turn is hidden: the map is black then. */
void w2d_drawStrategicMap(int16_t cities, int16_t again, uint32_t area, const uint8_t *rect, uint8_t *cities_drawn,
    const uint8_t *open, const uint8_t *hidden_turn, const uint8_t *reveal, const int16_t *quiet, const uint8_t *box,
    const uint8_t *game, uint8_t *source, uint8_t *target)
{
    const int small = area && l24_rd16(rect, AREA_W) <= SMALL && l24_rd16(rect, AREA_H) <= SMALL;
    if (((uint8_t)cities && *cities_drawn && !(uint8_t)again) || *open == 0)
        return;
    if (*hidden_turn && l24_rd16(game, L24_HIDDEN_MAP) && *reveal == 0) {
        W2D_CALL(w2d_l24_setColor)(0);
        const int16_t left = *quiet > 0 ? L24_DIALOG_X : L24_MAIN_X, top = *quiet > 0 ? L24_DIALOG_Y : L24_MAIN_Y;
        int16_t x = 0, y = 0, w = L24_STRIP_W, h = 0x138;
        if (area) {
            x = (int16_t)(l24_rd16(rect, AREA_X) * 2);
            y = (int16_t)(l24_rd16(rect, AREA_Y) * 2);
            w = (int16_t)(l24_rd16(rect, AREA_W) * 2);
            h = (int16_t)(l24_rd16(rect, AREA_H) * 2);
        }
        W2D_CALL(w2d_l24_fillScreen)((int16_t)(left + x), (int16_t)(top + y), (int16_t)(left + x + w - 1),
            (int16_t)(top + y + h - 1));
        return;
    }
    if (small) {
        const int16_t x = (int16_t)(l24_rd16(rect, AREA_X) < SMALL_X ? l24_rd16(rect, AREA_X) : SMALL_X);
        const int16_t y = (int16_t)(l24_rd16(rect, AREA_Y) < SMALL_Y ? l24_rd16(rect, AREA_Y) : SMALL_Y);
        for (int16_t k = 0; k < L24_STRIPS; ++k) {
            if (!l24_inStrip(k, y) || (k == 1 && y == L24_END_1))
                continue;
            const int16_t row = (int16_t)(y - l24_stripTop(k));
            copy_square((int16_t)(L24_LAND + k), (int16_t)(L24_SHOWN + k), x, row, 0, source, target);
            copy_square((int16_t)(L24_UNSEEN + k), (int16_t)(L24_SHOWN + k), x, row, 1, source, target);
        }
    } else {
        W2D_CALL(w2d_l24_resetStrat)();
    }
    if ((uint8_t)cities && (*cities_drawn == 0 || (uint8_t)again)) {
        W2D_CALL(w2d_l24_drawOwners)(small ? area : 0, -1);
        *cities_drawn = 1;
    } else {
        *cities_drawn = 0;
    }
    if (*quiet > 0)
        l24_stratToScreen(L24_DIALOG_X, L24_DIALOG_Y);
    else if (!small)
        l24_stratToMain(box);
}

/* 2.2.4 b21f:0577: makes the shown pictures: the land, and over it what the viewer has not seen. infos has the records
   of the mask, the shown and the land pictures, three each. */
void w2d_resetStrategicMap(const uint8_t *game, uint8_t *infos)
{
    enum { MASK_INFO = 0, SHOWN_INFO = 3, LAND_INFO = 6 };
    static const uint8_t order[L24_STRIPS] = { LAND_INFO, SHOWN_INFO, MASK_INFO };
    for (int16_t k = 0; k < 3 * L24_STRIPS; ++k)
        W2D_CALL(w2d_l24_pictureInfo)((int16_t)(L24_LAND + k), infos + (order[k / 3] + k % 3) * INFO);
    for (int16_t k = 0; k < L24_STRIPS; ++k) {
        const int16_t to = (int16_t)(SHOWN_INFO + k), land = (int16_t)(LAND_INFO + k);
        W2D_CALL(w2d_l24_setColor)(1);
        W2D_CALL(w2d_l24_fillRect)((int16_t)(L24_SHOWN + k), 0, 0, info_of(infos, to, INFO_W), info_of(infos, to, INFO_H));
        W2D_CALL(w2d_l24_mapPair)(info_of(infos, land, INFO_HANDLE), info_of(infos, to, INFO_HANDLE));
        uint32_t source = W2D_CALL(w2d_l24_firstBits)(info_of(infos, land, INFO_HANDLE));
        uint32_t target = W2D_CALL(w2d_l24_secondBits)(info_of(infos, to, INFO_HANDLE));
        W2D_CALL(w2d_l24_copyRect)(source, 0, 0, info_of(infos, land, INFO_W), info_of(infos, land, INFO_H), target, 0, 0,
            info_of(infos, land, INFO_W), info_of(infos, to, INFO_W));
        if (l24_rd16(game, L24_HIDDEN_MAP) == 0)
            continue;
        W2D_CALL(w2d_l24_mapPair)(info_of(infos, k, INFO_HANDLE), info_of(infos, to, INFO_HANDLE));
        source = W2D_CALL(w2d_l24_firstBits)(info_of(infos, k, INFO_HANDLE));
        target = W2D_CALL(w2d_l24_secondBits)(info_of(infos, to, INFO_HANDLE));
        W2D_CALL(w2d_l24_maskRect)(source, 0, 0, info_of(infos, k, INFO_W), info_of(infos, k, INFO_H), target, 0, 0,
            info_of(infos, k, INFO_W), info_of(infos, to, INFO_W));
    }
}

/* 2.2.4 b21f:07bf: puts the shown pictures on the screen, unless another side's hidden turn is on. */
void w2d_showStrategicMap(const uint8_t *hidden_turn, const uint8_t *reveal, const uint8_t *open, const int16_t *quiet,
    const uint8_t *box, const uint8_t *game)
{
    if ((*hidden_turn && l24_rd16(game, L24_HIDDEN_MAP) && *reveal == 0) || *open == 0)
        return;
    if (*quiet > 0)
        l24_stratToScreen(L24_DIALOG_X, L24_DIALOG_Y);
    else
        l24_stratToMain(box);
}

/* 2.2.4 b21f:2231: draws a marker over the map square (x, y) (cells is ds:0x2ca8). */
void w2d_drawStrategicMarker(int16_t x, int16_t y, int16_t marker, const uint8_t *cells)
{
    const int16_t left = (int16_t)(x * 2 - 6), top = (int16_t)(y * 2 - 6);
    l24_stratIcon(0, cells + marker * 8, left < 0 ? 0 : left, top < 0 ? 0 : top);
}

/* 2.2.4 b21f:2324: uncovers the map around the square (x, y) in the unseen mask: two squares each way for a city, a
   square that looks far or a side that does, else one. Then that part is drawn. */
void w2d_revealStrategicSquare(int16_t x, int16_t y, int16_t cities, const int16_t *viewer, const uint8_t *frozen,
    const uint8_t *loading, const int16_t *sight, const int16_t *quiet, const uint8_t *open, const uint8_t *game,
    const uint8_t *map, uint8_t *area)
{
    if (l24_rd16(game, L24_HIDDEN_MAP) == 0 || l24_unwatched(game, *viewer) || *frozen || *loading)
        return;
    const int far_sight = l24_terrain(game, map, x, y) == L24_TERRAIN_CITY || (map[l24_square(x, y) + 1] & 0x20) || *sight == 2;
    int16_t left = (int16_t)(x - (far_sight ? 2 : 1)), top = (int16_t)(y - (far_sight ? 2 : 1));
    int16_t w = far_sight ? 5 : 3, h = w;
    if (left < 0) {
        w = (int16_t)(w + left);
        left = 0;
    }
    if (top < 0) {
        h = (int16_t)(h + top);
        top = 0;
    }
    if (left + w >= L24_MAP_W)
        w = (int16_t)(L24_MAP_W - 1 - left);
    if (top + h >= L24_MAP_H)
        h = (int16_t)(L24_MAP_H - 1 - top);
    l24_wr16(area, AREA_X, (int16_t)(left * 2));
    l24_wr16(area, AREA_Y, (int16_t)(top * 2));
    l24_wr16(area, AREA_W, (int16_t)(w * 2));
    l24_wr16(area, AREA_H, (int16_t)(h * 2));
    W2D_CALL(w2d_l24_setColor)(0);
    for (int16_t k = 0; k < L24_STRIPS; ++k) {
        if (!l24_inStrip(k, (int16_t)(top * 2)) || (k == 1 && top * 2 == L24_END_1))
            continue;
        for (int16_t px = (int16_t)(left * 2); px <= (left + w) * 2; ++px) {
            for (int16_t py = (int16_t)(top * 2); py <= (top + h) * 2; ++py)
                W2D_CALL(w2d_l24_setPixel)((int16_t)(L24_UNSEEN + k), px, (int16_t)(py - l24_stripTop(k)));
        }
    }
    if (*quiet == 0 && *open)
        W2D_CALL(w2d_l24_drawStrat)((uint8_t)cities, 1, area);
}

/* 2.2.4 b21f:254e: makes the unseen mask anew from the squares the viewer has seen, two by two pixels each. */
void w2d_buildStrategicFog(const uint8_t *shown, const uint8_t *game, const uint8_t *seen)
{
    static const uint8_t first[L24_STRIPS] = { 0, 0x2b, 0x5d }, end[L24_STRIPS] = { 0x32, 0x64, L24_MAP_H };
    if (l24_rd16(game, L24_HIDDEN_MAP) == 0 || *shown == 0)
        return;
    W2D_CALL(w2d_l24_setColor)(1);
    W2D_CALL(w2d_l24_fillRect)(L24_UNSEEN, 0, 0, L24_STRIP_W, 0x72);
    W2D_CALL(w2d_l24_fillRect)(L24_UNSEEN + 1, 0, 0, L24_STRIP_W, 0x80);
    W2D_CALL(w2d_l24_fillRect)(L24_UNSEEN + 2, 0, 0, L24_STRIP_W, 0x7e);
    W2D_CALL(w2d_l24_setColor)(0);
    for (int16_t x = 0; x < L24_MAP_W; ++x) {
        for (int16_t y = 0; y < L24_MAP_H; ++y) {
            if ((seen[y * L24_MAP_W + x] & SQUARE_SEEN) == 0)
                continue;
            for (int16_t k = 0; k < L24_STRIPS; ++k) {
                if (y < first[k] || y >= end[k])
                    continue;
                const int16_t picture = (int16_t)(L24_UNSEEN + k), row = (int16_t)((y - first[k]) * 2);
                W2D_CALL(w2d_l24_setPixel)(picture, (int16_t)(x * 2), row);
                W2D_CALL(w2d_l24_setPixel)(picture, (int16_t)(x * 2 + 1), row);
                W2D_CALL(w2d_l24_setPixel)(picture, (int16_t)(x * 2), (int16_t)(row + 1));
                W2D_CALL(w2d_l24_setPixel)(picture, (int16_t)(x * 2 + 1), (int16_t)(row + 1));
            }
        }
    }
}
