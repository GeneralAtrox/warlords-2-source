#include "pilot_u.h"

#include "pilot_b.h"
#include "pilot_i.h"
#include "pilot_p.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* The workspace map tile byte at (x, y): rows of 0x70 from +0x6120. */
static uint16_t tileAt(int16_t x, int16_t y)
{
    return (uint16_t)(y * 0x70 + x + 0x6120);
}

static int isWater(uint8_t tile)
{
    return tile == 2 || tile == 3;
}

static int isLand(uint8_t tile)
{
    return tile == 4 || tile == 5 || tile == 7;
}

/* 1.02 4eb7:060c (FUN_4eb7_060c): smooths the map's terrain, in three passes, each tile change redrawn on the
   mini-map (4bed:03aa). 1) A tile 5, 6 or 7 with at least three of its four side neighbours 2 or 3 becomes 2.
   2) A tile 3 with no tile 5, 6 or 7 among its eight neighbours (4c49:11f5) becomes 2. 3) Over 1..0x6e by
   1..0x9a, a 2 or 3 tile whose two diagonal neighbours on one diagonal are 2 or 3 and whose other two
   diagonal neighbours are 4, 5 or 7 turns one of the land corners (a roll of 1d10 above 4 picks the first,
   otherwise the second) into 3. */
void w2c_smoothMapTerrain(W2cRandom *r, const uint8_t *miniMapOn, const uint8_t *miniTerrain, uint8_t *ws)
{
    (void)r;
    uint8_t *tile = ws;
    for (int16_t x = 0; x < 0x70; x++) {
        for (int16_t y = 0; y < 0x9c; y++) {
            uint8_t here = tile[tileAt(x, y)];
            if (here != 7 && here != 5 && here != 6)
                continue;
            int water = isWater(tile[tileAt(x, (int16_t)(y + 1))]);
            water += isWater(tile[tileAt(x, (int16_t)(y - 1))]);
            water += isWater(tile[tileAt((int16_t)(x + 1), y)]);
            water += isWater(tile[tileAt((int16_t)(x - 1), y)]);
            if (water >= 3) {
                tile[tileAt(x, y)] = 2;
                w2c_drawMiniMapCell(x, y, miniMapOn, miniTerrain, ws);
            }
        }
    }
    for (int16_t x = 0; x < 0x70; x++) {
        for (int16_t y = 0; y < 0x9c; y++) {
            if (tile[tileAt(x, y)] == 3 && !w2c_terrainNear(x, y, 7, ws) && !w2c_terrainNear(x, y, 5, ws) &&
                !w2c_terrainNear(x, y, 6, ws)) {
                tile[tileAt(x, y)] = 2;
                w2c_drawMiniMapCell(x, y, miniMapOn, miniTerrain, ws);
            }
        }
    }
    for (int16_t x = 1; x < 0x6f; x++) {
        for (int16_t y = 1; y < 0x9b; y++) {
            if (!isWater(tile[tileAt(x, y)]))
                continue;
            int16_t px = (int16_t)(x + 1), mx = (int16_t)(x - 1), py = (int16_t)(y + 1), my = (int16_t)(y - 1);
            if (isWater(tile[tileAt(px, py)]) && isWater(tile[tileAt(mx, my)]) &&
                isLand(tile[tileAt(px, my)]) && isLand(tile[tileAt(mx, py)])) {
                int16_t cx = W2C_ROLL(r, 1, 10, 0) > 4 ? mx : px, cy = cx == mx ? py : my;
                tile[tileAt(cx, cy)] = 3;
                w2c_drawMiniMapCell(cx, cy, miniMapOn, miniTerrain, ws);
            } else if (isWater(tile[tileAt(mx, py)]) && isWater(tile[tileAt(px, my)]) &&
                       isLand(tile[tileAt(mx, my)]) && isLand(tile[tileAt(px, py)])) {
                int16_t cx = W2C_ROLL(r, 1, 10, 0) > 4 ? px : mx, cy = cx == px ? py : my;
                tile[tileAt(cx, cy)] = 3;
                w2c_drawMiniMapCell(cx, cy, miniMapOn, miniTerrain, ws);
            }
        }
    }
}

/* 1.02 513d:0331 (FUN_513d_0331): finds a spot for a new city: x = 1d0x66+5, y = 1d0x92+5 are drawn until the
   2x2 block of tiles (offsets: the words at ds:0x2c4 for x and 0x2cc for y) has none of tiles 2, 3, 5, 6 or 10
   and no tile 10 beside any cell of it, or one step diagonally either way (terrain_near 4c49:11f5). The spot is
   then taken at once after four tries, or when tile 3 is beside one of (x,y), (x+1,y), (x,y+1), (x+1,y+1).
   It is appended to the city records (count word 3c04:0x157b, records 0x41 bytes from 0x157d: x, y), and its
   four tiles become 10 and are redrawn on the mini-map. */
void w2c_placeRandomCitySite(W2cRandom *r, const uint8_t *offsets, uint8_t *cityCount, uint8_t *cities,
                             const uint8_t *miniMapOn, const uint8_t *miniTerrain, uint8_t *ws)
{
    (void)r;
    int16_t tries = 0, done = 0, x = 0, y = 0;
    while (!done) {
        int ok = 1;
        x = W2C_ROLL(r, 1, 0x66, 5);
        y = W2C_ROLL(r, 1, 0x92, 5);
        for (int i = 0; i < 4; i++) {
            int16_t cx = (int16_t)(x + (int16_t)word16(offsets, (uint16_t)(2 * i)));
            int16_t cy = (int16_t)(y + (int16_t)word16(offsets, (uint16_t)(8 + 2 * i)));
            uint8_t t = ws[tileAt(cx, cy)];
            if (t == 3 || t == 2 || t == 10 || t == 6 || t == 5)
                ok = 0;
            if (w2c_terrainNear(cx, cy, 10, ws))
                ok = 0;
            if (w2c_terrainNear((int16_t)(cx + 1), (int16_t)(cy + 1), 10, ws))
                ok = 0;
            if (w2c_terrainNear((int16_t)(cx - 1), (int16_t)(cy - 1), 10, ws))
                ok = 0;
        }
        if (!ok)
            continue;
        if (tries < 4) {
            if (w2c_terrainNear(x, y, 3, ws))
                done = 1;
            if (w2c_terrainNear((int16_t)(x + 1), y, 3, ws))
                done = 1;
            if (w2c_terrainNear(x, (int16_t)(y + 1), 3, ws))
                done = 1;
            if (w2c_terrainNear((int16_t)(x + 1), (int16_t)(y + 1), 3, ws))
                done = 1;
            tries++;
        } else {
            done = 1;
        }
    }
    uint16_t record = (uint16_t)(word16(cityCount, 0) * 0x41);
    put16(cities, record, (uint16_t)x);
    put16(cities, (uint16_t)(record + 2), (uint16_t)y);
    put16(cityCount, 0, (uint16_t)(word16(cityCount, 0) + 1));
    for (int i = 0; i < 4; i++) {
        int16_t cx = (int16_t)(x + (int16_t)word16(offsets, (uint16_t)(2 * i)));
        int16_t cy = (int16_t)(y + (int16_t)word16(offsets, (uint16_t)(8 + 2 * i)));
        ws[tileAt(cx, cy)] = 10;
        w2c_drawMiniMapCell(cx, cy, miniMapOn, miniTerrain, ws);
    }
}

/* 1.02 5311:08f6 (FUN_5311_08f6): picks one of `count` candidate points for a new city. table holds words: x at
   +0, y at +0x64, marked at +0x12c, distance to the nearest city at +0x190 (-1 in element 0 means not yet
   worked out: each is then set to the least map distance, at most 10000, to a city record), and distance to the
   nearest marked candidate at +0x1f4 (worked out for each unmarked one). Each unmarked candidate at least 10
   from a marked one scores max(0, 30 - city distance) + 1d15+1 (rolled only for those); the highest, the later
   index winning no tie, is returned, or -1. */
int16_t w2c_pickSpacedCityCandidate(W2cRandom *r, uint8_t *table, int16_t count, const uint8_t *cityCount,
                                    const uint8_t *cities)
{
    (void)r;
    int16_t best = -1, bestScore = -1;
    uint16_t i, j;
    if ((int16_t)word16(table, 0x190) == -1) {
        for (i = (uint16_t)count; i != 0;) {
            int16_t nearest = 0x2710;
            i--;
            for (j = word16(cityCount, 0); j != 0;) {
                j--;
                int16_t d = w2c_mapDistance((int16_t)word16(table, (uint16_t)(2 * i)),
                                            (int16_t)word16(table, (uint16_t)(0x64 + 2 * i)),
                                            (int16_t)word16(cities, (uint16_t)(j * 0x41)),
                                            (int16_t)word16(cities, (uint16_t)(j * 0x41 + 2)));
                if (d < nearest)
                    nearest = d;
            }
            put16(table, (uint16_t)(0x190 + 2 * i), (uint16_t)nearest);
        }
    }
    for (i = (uint16_t)count; i != 0;) {
        int16_t nearest = 0x2710;
        i--;
        if (word16(table, (uint16_t)(0x12c + 2 * i)) != 0)
            continue;
        for (j = (uint16_t)count; j != 0;) {
            j--;
            if (word16(table, (uint16_t)(0x12c + 2 * j)) == 0)
                continue;
            int16_t d = w2c_mapDistance((int16_t)word16(table, (uint16_t)(2 * i)),
                                        (int16_t)word16(table, (uint16_t)(0x64 + 2 * i)),
                                        (int16_t)word16(table, (uint16_t)(2 * j)),
                                        (int16_t)word16(table, (uint16_t)(0x64 + 2 * j)));
            if (d < nearest)
                nearest = d;
        }
        put16(table, (uint16_t)(0x1f4 + 2 * i), (uint16_t)nearest);
    }
    for (i = (uint16_t)count; i != 0;) {
        i--;
        if (word16(table, (uint16_t)(0x12c + 2 * i)) != 0 || (int16_t)word16(table, (uint16_t)(0x1f4 + 2 * i)) < 10)
            continue;
        int16_t roll = W2C_ROLL(r, 1, 15, 1);
        int16_t bonus = (int16_t)(30 - (int16_t)word16(table, (uint16_t)(0x190 + 2 * i)));
        int16_t score = (int16_t)((bonus < 0 ? 0 : bonus) + roll);
        if (score > bestScore) {
            bestScore = score;
            best = (int16_t)i;
        }
    }
    return best;
}

/* 1.02 57ea:164e (FUN_57ea_164e): for army `army` (record 0x16 bytes from map +0x8880; x at +0, y at +2),
   looks over every city record (from the last down) whose map tile (the low byte of the word at row 0xe0 +
   2x in map) is of kind 10 in the table at 3c04:0x710 and whose flag byte +0x11e + city in the AI block
   (far pointer ds:0x40ee) has bit 0 set, and takes the one with the least map distance to the army plus 1d10.
   It writes that city's x-1 and y-1 through outX and outY and returns 1, or returns 0 when none qualifies. */
int16_t w2c_pickNearbyCitySite(W2cRandom *r, int16_t army, uint8_t *outX, uint8_t *outY, const uint8_t *map,
                               const uint8_t *tileKinds, const uint8_t *cityCount, const uint8_t *cities,
                               const uint8_t *ai)
{
    (void)r;
    int16_t armyX = (int16_t)word16(map, (uint16_t)(army * 0x16 + 0x8880));
    int16_t armyY = (int16_t)word16(map, (uint16_t)(army * 0x16 + 0x8882));
    int16_t best = 0x2710, found = -1;
    for (uint16_t city = word16(cityCount, 0); city != 0;) {
        city--;
        int16_t cx = (int16_t)word16(cities, (uint16_t)(city * 0x41));
        int16_t cy = (int16_t)word16(cities, (uint16_t)(city * 0x41 + 2));
        uint8_t tile = map[(uint16_t)(cy * 0xe0 + cx * 2)];
        if (tileKinds[tile] != 10 || (ai[(uint16_t)(0x11e + city)] & 1) == 0)
            continue;
        int16_t score = w2c_mapDistance(cx, cy, armyX, armyY);
        score = (int16_t)(score + W2C_ROLL(r, 1, 10, 0));
        if (score < best) {
            best = score;
            found = (int16_t)city;
        }
    }
    if (found == -1)
        return 0;
    put16(outX, 0, (uint16_t)(word16(cities, (uint16_t)(found * 0x41)) - 1));
    put16(outY, 0, (uint16_t)(word16(cities, (uint16_t)(found * 0x41 + 2)) - 1));
    return 1;
}

/* 1.02 4fc9:0029 (FUN_4fc9_0029): 1d5+3 times picks a point near (x, y): each coordinate moves by 1d3 times
   one of the eight neighbour deltas (words at ws+0xbc, 4 bytes apart, x then y; 1d8-1 picks the delta). The
   point is clamped to the map (4bed:0470); a tile 7 there becomes 8 and is redrawn on the mini-map. */
void w2c_scatterTerrainAroundPoint(W2cRandom *r, int16_t x, int16_t y, const uint8_t *miniMapOn,
                                   const uint8_t *miniTerrain, uint8_t *ws)
{
    (void)r;
    int16_t count = W2C_ROLL(r, 1, 5, 3);
    for (int16_t i = 0; i < count; i++) {
        int16_t step = W2C_ROLL(r, 1, 3, 0);
        int16_t pick = W2C_ROLL(r, 1, 8, -1);
        int16_t px = (int16_t)(x + (int16_t)(step * (int16_t)word16(ws, (uint16_t)(pick * 4 + 0xbc))));
        step = W2C_ROLL(r, 1, 3, 0);
        pick = W2C_ROLL(r, 1, 8, -1);
        int16_t py = (int16_t)(y + (int16_t)(step * (int16_t)word16(ws, (uint16_t)(pick * 4 + 0xbe))));
        w2c_clampMapPoint(&px, &py);
        if (ws[tileAt(px, py)] == 7) {
            ws[tileAt(px, py)] = 8;
            w2c_drawMiniMapCell(px, py, miniMapOn, miniTerrain, ws);
        }
    }
}
