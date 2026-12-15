#include "strategic_map.h"
#include "game_world.h"
#include "setup_draw.h"
#include <stdio.h>
#include <string.h>

enum {
    PLAIN = 0, COLOUR_MAPS = 1024, ROADS = 1024 + 96, TABLE = 256, ROAD = 20,
    MAP_W = W2C_MAP_WIDTH, MAP_H = W2C_MAP_HEIGHT, MARKERS = 9, BOX = 0xf, MARKER_PICTURE = 9
};

/* DS 2c2e: the city markers, owners 0 to 7 and neutral. DOS picture 7 is the
 * masked view of the file picture 9 comes from (its table entry: group 9). */
static const int16_t marker_rect[MARKERS][4] = {
    {0, 30, 16, 8}, {16, 30, 16, 8}, {32, 30, 16, 8}, {48, 30, 16, 8}, {64, 30, 16, 8},
    {80, 30, 16, 8}, {96, 30, 16, 8}, {112, 30, 16, 8}, {128, 30, 16, 8}};

int w2c_loadMapColors(W2cMapColors *colors, const char *install, int terrain)
{
    char path[600];
    memset(colors, 0, sizeof(*colors));
    snprintf(path, sizeof(path), "%s/TERRAIN%d/MAPCOLOR.DAT", install, terrain);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(colors->bytes, 1, W2C_MAPCOLOR_BYTES, f);
    fclose(f);
    return n == W2C_MAPCOLOR_BYTES;
}

static uint8_t colour(const W2cMapColors *c, int16_t set, int table_byte)
{
    int index = (int8_t)table_byte, at = COLOUR_MAPS + set * 32 + index * 2;
    if (at < 0 || at + 1 >= (int)sizeof(c->bytes)) return 0;
    return (uint8_t)(c->bytes[at] | c->bytes[at + 1] << 8);
}

void w2c_buildStrategicMap(const W2cMapColors *c, int16_t set, const uint16_t *tiles, const uint8_t *overlay,
                           uint8_t *pixels)
{
    if (set != 1 && set != 2) set = 0;
    for (int x = 0; x < MAP_W; ++x)
        for (int y = 0; y < MAP_H; ++y) {
            int di = tiles[y * MAP_W + x] & 0xff, road = overlay[y * MAP_W + x] & 0x1f;
            uint8_t *p = pixels + 2 * y * W2C_STRATEGIC_W + 2 * x, quarter[4];
            if (road) di = road - 1;
            for (int k = 0; k < 4; ++k) {
                if (di >= 0x50 && di < 0x60) quarter[k] = 4;
                else if (road) quarter[k] = colour(c, set, c->bytes[ROADS + k * ROAD + di]);
                else quarter[k] = colour(c, set, c->bytes[PLAIN + k * TABLE + di]);
            }
            p[0] = quarter[0];
            p[1] = quarter[1];
            p[W2C_STRATEGIC_W] = quarter[2];
            p[W2C_STRATEGIC_W + 1] = quarter[3];
        }
}

static int explored(const uint8_t *overlay, int x, int y)
{
    return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H && (overlay[y * MAP_W + x] & 0x20);
}

/* 834b:0ed7(NULL, -1): a city marker where the city still stands (its tile
 * is of class 10), through the explored tiles on a hidden map. */
static void city_markers(W2cUi *ui, const W2cGame *g, int hidden)
{
    for (int i = 0; i < g->rules.city_count; ++i) {
        int x = g->cities[i].position.x, y = g->cities[i].position.y;
        if (hidden && !explored(g->overlay, x, y) && !explored(g->overlay, x + 1, y) &&
            !explored(g->overlay, x, y + 1) && !explored(g->overlay, x + 1, y + 1))
            continue;
        if (g->scenario[0x710 + (g->tiles[y * MAP_W + x] & 0xff)] != 10) continue;
        int owner = g->cities[i].owner == 15 ? 8 : g->cities[i].owner;
        if (owner < 0 || owner >= MARKERS) continue;
        /* The picture holds each marker eight times, shifted a pixel further
         * right in each row; the copy lands on an 8-pixel boundary. */
        const int16_t *r = marker_rect[owner];
        int px = x * 2 - 1, shift = px & 7;
        w2c_setupPictureKey(ui, MARKER_PICTURE, r[0], r[1] + shift * r[3], r[2], r[3],
                            W2C_STRATEGIC_X + (px >> 3) * 8, W2C_STRATEGIC_Y + y * 2 - 1, 1);
    }
}

/* 8961:0698: two-pixel white lines round the 18 by 18 pixels of the view. */
static void view_box(W2cUi *ui, W2cPoint centre)
{
    int vx = centre.x < 5 ? 0 : centre.x - 4, vy = centre.y < 5 ? 0 : centre.y - 4;
    if (vx > 0x66) vx = 0x67;
    if (vy > 0x92) vy = 0x93;
    int x = vx * 2 + W2C_STRATEGIC_X, y = vy * 2 + W2C_STRATEGIC_Y;
    static const int edge[4] = {0, 1, 16, 17};
    for (int i = 0; i < 4; ++i) {
        w2c_uiFill(ui, x, y + edge[i], 18, 1, BOX);
        w2c_uiFill(ui, x + edge[i], y, 1, 18, BOX);
    }
}

void w2c_drawStrategicMap(W2cUi *ui, const uint8_t *pixels, W2cPoint centre)
{
    const W2cGame *g = &w2c_game;
    int side = g->rules.current_side, hidden = g->rules.hidden_map != 0;
    int shown_any = g->scenario[0x159] | g->scenario[0x15a];
    if (hidden && g->turn.levels[side] != 0 && !shown_any) return;
    for (int y = 0; y < W2C_STRATEGIC_H; ++y) {
        uint8_t *row = ui->scene + (W2C_STRATEGIC_Y + y) * W2_SCREEN_WIDTH + W2C_STRATEGIC_X;
        for (int x = 0; x < W2C_STRATEGIC_W; ++x)
            row[x] = !hidden || explored(g->overlay, x / 2, y / 2) ? pixels[y * W2C_STRATEGIC_W + x] : 0;
    }
    city_markers(ui, g, hidden);
    view_box(ui, centre);
    ui->dirty = 1;
}
