#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dlane24_remap.h"

/* The files behind the strategic map in Deluxe 2.2.4: its pictures (segment b21f), and the colours it is painted from
   when a map has none (segment b538, see dlane24_remap.h). */

enum { PLACE_SCENARIO = 6, PLACE_GAME = 8, PLACE_TERRAIN = 1, OPEN_READ = -0x7fff, PATH = 80 };
enum { MAPCOL_SIZE = 0x542, LINE = 0x7f, NAME = 0x14, TEXT = 0x32, NUMBERS = 4, PATTERN = 64 };

static void set_path(uint8_t *path, const char *format, const uint8_t *name)
{
    snprintf((char *)path, PATH, format, (const char *)name);
}

static void name_strip(int16_t picture, uint8_t *path, const char *format, const uint8_t *scenario)
{
    set_path(path, format, scenario);
    W2D_CALL(w2d_l24_nameLand)(picture, path);
}

static void save_strip(int16_t picture, uint8_t *path, const char *format, const uint8_t *scenario, int16_t bottom)
{
    set_path(path, format, scenario);
    W2D_CALL(w2d_l24_savePicture)(picture, path, 0, 0, L24_STRIP_W - 1, bottom);
}

static int is_random(const uint8_t *scenario)
{
    return _stricmp((const char *)scenario, "random") == 0;
}

/* 2.2.4 b21f:271f: gives the land pictures the scenario's files. Without them, and for a random map, the land is
   painted, and kept as the scenario's files when it has a directory of its own. */
void w2d_prepareStrategicMap(const uint8_t *scenario, uint8_t *path)
{
    if (!is_random(scenario)) {
        set_path(path, "%s\\strat0.pcx", scenario);
        if (W2D_CALL(w2d_l24_resourceExists)(PLACE_SCENARIO, path)) {
            name_strip(L24_LAND, path, "%s\\strat0", scenario);
            name_strip(L24_LAND + 1, path, "%s\\strat1", scenario);
            name_strip(L24_LAND + 2, path, "%s\\strat2", scenario);
            return;
        }
    }
    if (!W2D_CALL(w2d_l24_loadColors)())
        return;
    W2D_CALL(w2d_l24_buildStrat)();
    W2D_CALL(w2d_l24_freeColors)();
    if (is_random(scenario))
        return;
    set_path(path, "scenario\\%s\\scenario.dat", scenario);
    if (W2D_CALL(w2d_l24_fileExists)(path) == 0)
        return;
    save_strip(L24_LAND, path, "scenario\\%s\\strat0.pcx", scenario, 0x71);
    save_strip(L24_LAND + 1, path, "scenario\\%s\\strat1.pcx", scenario, 0x7f);
    save_strip(L24_LAND + 2, path, "scenario\\%s\\strat2.pcx", scenario, 0x7d);
}

/* 2.2.4 b21f:28a7: paints the square (x, y) again; alone loads the colours for it and frees them. */
void w2d_remapStrategicSquare(int16_t alone, int16_t x, int16_t y)
{
    if ((uint8_t)alone && !W2D_CALL(w2d_l24_loadColors)())
        return;
    W2D_CALL(w2d_l24_updateSquare)(x, y);
    if ((uint8_t)alone)
        W2D_CALL(w2d_l24_freeColors)();
}

/* 2.2.4 b21f:28d8: loads the colours for several squares; 0 when that fails. */
uint8_t w2d_openStrategicColors(void)
{
    return W2D_CALL(w2d_l24_loadColors)();
}

/* 2.2.4 b21f:28e2 */
void w2d_closeStrategicColors(void)
{
    W2D_CALL(w2d_l24_freeColors)();
}

static const char *read_number(const char *text, uint8_t *to)
{
    char *end;
    const long value = strtol(text, &end, 10);
    if (end == text)
        return text;
    l24_wr16(to, 0, (int16_t)value);
    return *end == ',' ? end + 1 : end;
}

/* One colour record: its kind, a comma, and as many numbers as that kind has; for the patterned kinds then the 8 by 8
   pattern, a digit a pixel. */
static void read_ink(const uint8_t *line, uint8_t *ink)
{
    static const uint8_t counts[] = { 1, 4, 9, 4, 3, 2, 5, 7, 6 }, sloped[] = { 7, 0, 1, 2, 3, 4, 5, 6, 8 };
    const uint8_t kind = (uint8_t)(line[0] - '0');
    const char *text = (const char *)line + 2;
    ink[L24_INK_KIND] = kind;
    if (kind > L24_INK_PATTERN_EDGED)
        return;
    for (int16_t i = 0; i < counts[kind]; ++i)
        text = read_number(text, ink + 2 * (kind == L24_INK_SLOPES ? sloped[i] : i));
    if (kind != L24_INK_PATTERNED && kind != L24_INK_PATTERN_EDGED)
        return;
    uint8_t *const pattern = ink + L24_INK_PATTERN;
    if (*text) {
        const size_t length = strlen(text) < PATTERN ? strlen(text) : PATTERN;
        memcpy(pattern, text, length);
        pattern[length] = 0;
    }
    pattern[PATTERN] = 0;
    for (int16_t i = 0; i < PATTERN; ++i)
        pattern[i] = (uint8_t)(pattern[i] - '0');
}

static uint8_t give_up(int16_t handle)
{
    W2D_CALL(w2d_l24_unlockBlock)(handle);
    W2D_CALL(w2d_l24_freeBlock)(handle);
    return 0;
}

/* 2.2.4 b538:0000: loads mapcol.dat and the terrain set's terrinfo.dat into a new EMS block; 0 when there is no memory
   or a file is missing. colors is the block. */
uint8_t w2d_loadStrategicColors(int16_t *handle, uint32_t *address, uint8_t *path, const uint8_t *directory,
    uint8_t *colors, uint8_t *line)
{
    uint8_t *const info = colors + L24_TERRINFO;
    *handle = W2D_CALL(w2d_l24_allocBlock)(0x4bf3);
    if (*handle == 0)
        return 0;
    *address = W2D_CALL(w2d_l24_lockColors)(*handle);
    set_path(path, "mapcol.dat", directory);
    int16_t file = W2D_CALL(w2d_l24_openResource)(PLACE_GAME, path, OPEN_READ);
    if (file < 0)
        return give_up(*handle);
    W2D_CALL(w2d_l24_readFile)(file, colors, MAPCOL_SIZE);
    W2D_CALL(w2d_l24_closeFile)(file);
    W2D_CALL(w2d_l24_unlockBlock)(*handle);
    *address = W2D_CALL(w2d_l24_lockColors)(*handle);
    set_path(path, "%s\\terrinfo.dat", directory);
    file = W2D_CALL(w2d_l24_openResource)(PLACE_TERRAIN, path, OPEN_READ);
    if (file < 0)
        return give_up(*handle);
    W2D_CALL(w2d_l24_readLine)(file, line, LINE);
    read_number((const char *)line, info);
    for (int16_t i = 0; i < L24_TERRAINS; ++i)
        W2D_CALL(w2d_l24_readLine)(file, info + 1 + i * NAME, NAME - 1);
    for (int16_t i = 0; i < L24_TERRAINS; ++i)
        W2D_CALL(w2d_l24_readLine)(file, info + 0xc9 + i * TEXT, TEXT - 1);
    W2D_CALL(w2d_l24_readLine)(file, colors + L24_BASE_PICTURE, 0xf);
    for (int16_t i = 0; i < L24_TERRAINS; ++i) {
        W2D_CALL(w2d_l24_readLine)(file, line, LINE);
        read_ink(line, colors + L24_INKS + i * L24_INK_SIZE);
    }
    for (int16_t i = 0; i < NUMBERS; ++i) {
        W2D_CALL(w2d_l24_readLine)(file, line, LINE);
        read_number((const char *)line, colors + L24_NUMBERS + i);
    }
    W2D_CALL(w2d_l24_closeFile)(file);
    W2D_CALL(w2d_l24_unlockBlock)(*handle);
    return 1;
}

/* 2.2.4 b538:067a */
void w2d_freeStrategicColors(const int16_t *handle)
{
    W2D_CALL(w2d_l24_freeBlock)(*handle);
}

/* 2.2.4 b538:2085: one of the four numbers at the end of terrinfo.dat, as a byte. */
uint8_t w2d_strategicTerrainNumber(int16_t number, const uint8_t *colors)
{
    return colors[L24_NUMBERS + (uint16_t)number];
}
