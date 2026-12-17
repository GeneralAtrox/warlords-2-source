#include "dlane23_e.h"

#include <stdio.h>

/* 2.2.4 9bca:009c: choosing the scenario's terrain, palette, army, shield and city art sets after a load. */

enum { GROUP_TERRAIN = 1, GROUP_ARMY = 2, GROUP_CITY = 3, GROUP_SHIELD = 4, GROUP_SCENARIO = 6 };
enum { OPEN_READ = 0x8001 };

/* The set names at ds:0x22a4, ten bytes each. */
enum { TERRAIN = 0x00, OLD_TERRAIN = 0x0a, OLD_ARMY = 0x14, SHIELD = 0x1e, CITY = 0x28 };
/* ds:0x8d78: three colour-cycle rows (first, length, delay), the flight word and the palette's path. */
enum { ANIM_ROWS = 3, ANIM_ROW = 6, FLIGHT = 0x12, PALETTE = 0x26 };
/* The scenario record at ds:0x9ba3 keeps its directory at +0x14. */
enum { SCENARIO_DIRECTORY = 0x14 };
/* The frame (bp-0x32..bp-1): a 40-byte name at 0, the line counter, the file handle and the three scanned words. */
enum { COUNTER = 0x28, FILE_HANDLE = 0x2a, DELAY = 0x2c, LENGTH = 0x2e, FIRST = 0x30 };
enum { SCENERY_SHEETS = 12, ROAD_SHEETS = 2, ARMY_SHEETS = 9, CITY_SHEETS = 3, TERRAIN_LINES = 0x24 };
enum { SCENERY_ID = 0x84, ROAD_ID = 0x90, CITYBACK_ID = 0xbc, ARMY_ID = 0x7a, ARMY_SHIELDS_ID = 0x83 };
enum { SHIELDS_ID = 0x76, TINY_SHIELDS_ID = 0x77, FLAGS_ID = 0x78, CITY_ID = 0xa4 };

/* Borland strcpy (1000:5632). */
static void copy_text(uint8_t *to, const uint8_t *from)
{
    while ((*to++ = *from++) != 0) {
    }
}

/* Borland stricmp (1000:5701) == 0. */
static int same_name(const uint8_t *a, const uint8_t *b)
{
    for (;; ++a, ++b) {
        uint8_t x = *a >= 'a' && *a <= 'z' ? (uint8_t)(*a - 0x20) : *a;
        uint8_t y = *b >= 'a' && *b <= 'z' ? (uint8_t)(*b - 0x20) : *b;
        if (x != y)
            return 0;
        if (x == 0)
            return 1;
    }
}

/* Borland sprintf (1000:5506) with one name, with a set's name twice, or a set's name twice and a number. */
static void format_name(uint8_t *to, const char *form, const uint8_t *name)
{
    sprintf((char *)to, form, (const char *)name);
}

static void format_set(uint8_t *to, const char *form, const uint8_t *name)
{
    sprintf((char *)to, form, (const char *)name, (const char *)name);
}

static void format_sheet(uint8_t *to, const char *form, const uint8_t *name, int16_t number)
{
    sprintf((char *)to, form, (const char *)name, (const char *)name, number);
}

static uint8_t exists(int16_t group, const uint8_t *path)
{
    return W2D_CALL(w2d_l23_e_resourceExists)(group, path);
}

static void name_bitmap(int16_t id, const uint8_t *path)
{
    W2D_CALL(w2d_l23_e_setBmapName)(id, path);
}

/* A new terrain set (missing scen00.pcx falls back to grass) names its scenery, roads and city background and
   forgets the city set, so the city pictures are made again. */
static void name_terrain(uint8_t *sets, uint8_t *path)
{
    uint8_t *terrain = sets + TERRAIN;
    int16_t k;

    format_name(path, "%s\\scen00.pcx", terrain);
    if (!exists(GROUP_TERRAIN, path))
        copy_text(terrain, (const uint8_t *)"grass");
    copy_text(sets + OLD_TERRAIN, terrain);
    for (k = 0; k < SCENERY_SHEETS; ++k) {
        sprintf((char *)path, "%s\\scen%02d", (const char *)terrain, k);
        name_bitmap((int16_t)(SCENERY_ID + k), path);
    }
    for (k = 0; k < ROAD_SHEETS; ++k) {
        sprintf((char *)path, "%s\\road%d", (const char *)terrain, k);
        name_bitmap((int16_t)(ROAD_ID + k), path);
    }
    format_name(path, "%s\\cityback", terrain);
    name_bitmap(CITYBACK_ID, path);
    sets[CITY] = 0;
}

/* The flight word is line 37 of TERRAIN\terrinfo.dat ("flight" when the file is missing). */
static void read_flight(const uint8_t *terrain, uint8_t *art, uint8_t *path, uint8_t *text, uint8_t *frame)
{
    int16_t handle, k;

    copy_text(art + FLIGHT, (const uint8_t *)"flight");
    format_name(path, "%s\\terrinfo.dat", terrain);
    handle = W2D_CALL(w2d_l23_e_openResource)(GROUP_TERRAIN, path, OPEN_READ);
    l23e_wr16(frame, FILE_HANDLE, handle);
    if (handle < 0)
        return;
    for (k = 0; k < TERRAIN_LINES; ++k)
        W2D_CALL(w2d_l23_e_readLine)(handle, text, 0x4f);
    l23e_wr16(frame, COUNTER, k);
    W2D_CALL(w2d_l23_e_readLine)(handle, art + FLIGHT, 10);
    W2D_CALL(w2d_l23_e_fileClose)(handle);
}

/* Up to three colour-cycle rows from anim.pal (the scenario's when its palette was used); the rest start at -1.
   The original leaves this file open. */
static void read_cycles(const uint8_t *scenario, const uint8_t *terrain, int16_t group, uint8_t *art,
                        uint8_t *path, uint8_t *frame)
{
    int16_t handle, k = 0;

    format_name(path, "%s\\anim.pal", group == GROUP_SCENARIO ? scenario + SCENARIO_DIRECTORY : terrain);
    handle = W2D_CALL(w2d_l23_e_openResource)(group != 0 ? group : GROUP_TERRAIN, path, OPEN_READ);
    l23e_wr16(frame, FILE_HANDLE, handle);
    if (handle < 0)
        return;
    while (k < ANIM_ROWS && W2D_CALL(w2d_l23_e_readLine)(handle, frame, 0x28) > 0) {
        W2D_CALL(w2d_l23_e_scan)(frame, L23E_DATA(0x2361), frame + FIRST, frame + LENGTH, frame + DELAY);
        l23e_wr16(art, ANIM_ROW * k, l23e_rd16(frame, FIRST));
        l23e_wr16(art, ANIM_ROW * k + 2, l23e_rd16(frame, LENGTH));
        l23e_wr16(art, ANIM_ROW * k + 4, l23e_rd16(frame, DELAY));
        ++k;
    }
    for (; k < ANIM_ROWS; ++k)
        l23e_wr16(art, ANIM_ROW * k, -1);
}

/* The army set (NAME\NAME.arm, else Erythea) names its nine unit sheets and its shields when it changed. */
static void name_army(const uint8_t *scenario, uint8_t *sets, uint8_t *path, uint8_t *text, uint8_t *name)
{
    int16_t k;

    if (!W2D_CALL(w2d_l23_e_armyCode)(scenario, name) || (format_set(path, "%s\\%s.arm", name),
                                                         !exists(GROUP_ARMY, path))) {
        copy_text(name, (const uint8_t *)"Erythea");
        format_set(path, "%s\\%s.arm", name);
    }
    format_set(path, "%s\\%s.arm", name);
    if (!exists(GROUP_ARMY, path) || same_name(sets + OLD_ARMY, name))
        return;
    for (k = 0; k < ARMY_SHEETS; ++k) {
        format_sheet(text, "%s\\%s%d", name, k);
        name_bitmap((int16_t)(ARMY_ID + k), text);
    }
    format_set(text, "%s\\%ss", name);
    name_bitmap(ARMY_SHIELDS_ID, text);
    copy_text(sets + OLD_ARMY, name);
}

/* The shield set (NAME\NAMEs.pcx, else erythea) names its large and tiny shields and its flags. */
static void name_shields(const uint8_t *scenario, uint8_t *sets, uint8_t *path, uint8_t *text, uint8_t *name)
{
    uint8_t found = W2D_CALL(w2d_l23_e_shieldCode)(scenario, name);

    if (found) {
        format_set(path, "%s\\%ss.pcx", name);
        found = exists(GROUP_SHIELD, path);
    }
    if (!found)
        copy_text(name, (const uint8_t *)"erythea");
    format_set(text, "%s\\%ss", name);
    copy_text(sets + SHIELD, name);
    name_bitmap(SHIELDS_ID, text);
    format_set(text, "%s\\%st", name);
    name_bitmap(TINY_SHIELDS_ID, text);
    format_set(path, "%s\\%s", name);
    name_bitmap(FLAGS_ID, path);
}

/* The city set (NAME\NAME.cit, else Erythea). Its three sheets are named from the resolved name even when the
   set falls back to Erythea. */
static void name_cities(const uint8_t *scenario, uint8_t *sets, uint8_t *path, uint8_t *text, uint8_t *name)
{
    uint8_t found = W2D_CALL(w2d_l23_e_cityCode)(scenario, name);
    int16_t k;

    if (found)
        format_set(path, "%s\\%s.cit", name);
    copy_text(sets + CITY, found && exists(GROUP_CITY, path) ? name : (const uint8_t *)"Erythea");
    for (k = 0; k < CITY_SHEETS; ++k) {
        format_sheet(text, "%s\\%s%d", name, k);
        name_bitmap((int16_t)(CITY_ID + k), text);
    }
}

void w2d_assignScenarioArtSets(const uint8_t *scenario, uint8_t *sets, int16_t *group, uint8_t *art,
                               uint8_t *path, uint8_t *text, uint8_t *frame)
{
    /* The name is the frame's first 40 bytes; the terrain set is the first of the set names. */
    uint8_t *name = frame, *terrain = sets;

    W2D_CALL(w2d_l23_e_terrainCode)(scenario, terrain);
    format_name(name, "%s\\w2deluxe.pal", scenario + SCENARIO_DIRECTORY);
    if (exists(GROUP_SCENARIO, name)) {
        *group = GROUP_SCENARIO;
        copy_text(art + PALETTE, name);
    } else {
        format_name(name, "%s\\w2deluxe.pal", terrain);
        *group = exists(GROUP_TERRAIN, name) ? GROUP_TERRAIN : 0;
        if (*group != 0)
            copy_text(art + PALETTE, name);
    }
    if (!same_name(sets + OLD_TERRAIN, terrain))
        name_terrain(sets, path);
    read_flight(terrain, art, path, text, frame);
    read_cycles(scenario, terrain, *group, art, path, frame);
    name_army(scenario, sets, path, text, name);
    name_shields(scenario, sets, path, text, name);
    name_cities(scenario, sets, path, text, name);
    W2D_CALL(w2d_l23_e_rebuildCity)();
}
