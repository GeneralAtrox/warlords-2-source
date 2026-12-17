#include "random_panel.h"
#include <stdio.h>
#include <string.h>

/* WARLORD2.EXE 1.02a 7f6f:0332, 011e, 063a, 0661, 0512, 0571, 0e0f, 0e5d.
 * The tables are the program's own (DS 2904 to 2a2f). */

enum {
    TERRAIN_BUTTON = 104, ALLIES_BUTTON = 105, FIRST_SLIDER = 106, FIRST_RANDOM = 110,
    BUTTON_PICTURE = 1, TERRAIN_FILE_GROUP = 36, LABEL_GROUP = 2, ALLIES_GROUP = 3,
    TERRAIN_RECORD = 0x34
};

/* DS 2904: what each slider position stands for; DS 293c: how it is shown. */
static const int amounts[4][7] = {
    {5, 7, 9, 11, 13, 15, 17}, {5, 7, 9, 11, 13, 15, 17},
    {70, 75, 80, 85, 90, 95, 100}, {9, 11, 13, 15, 17, 19, 21}
};
static const char *const formats[4] = {"(%d%%)", "(%d%%)", "(%d)", "(%d%%)"};

/* DS 2954 (the whole panel) and 296c (one part each), x y w h. */
static const int panel_box[4] = {328, 200, 264, 225};
static const int part_box[6][4] = {
    {332, 215, 256, 20}, {332, 245, 256, 20}, {332, 275, 256, 20}, {332, 305, 256, 20},
    {336, 340, 256, 20}, {336, 365, 256, 20}
};
/* DS 299c labels (right edge, top), 29b0 values (x), 29c0 and 29d0 the
 * slider pictures, 29f0 the picture of each position, 2a28 "random". */
enum {
    LABEL_RIGHT = 376, LABEL_TOP = 215, VALUE_X = 504, SLIDER_X = 384, SLIDER_TOP = 216,
    SLIDER_W = 120, SLIDER_H = 20, ROW_STEP = 30, SOURCE_X = 496, SOURCE_TOP = 80,
    SOURCE_RANDOM = 220, TEXT_X = 336, TERRAIN_Y = 340, ALLIES_Y = 365
};

void w2c_randomMapDefaults(W2cRandomMap *map)
{
    static const int value[4] = {3, 3, 2, 3};
    for (int i = 0; i < 4; ++i) {
        map->value[i] = value[i];
        map->chosen[i] = 1;
    }
    map->terrain = 0;
    map->allies = 0;
}

static FILE *open_terrain(W2cUi *ui, int *count)
{
    const char *name = w2c_string(&ui->files, TERRAIN_FILE_GROUP, 0);
    char path[600];
    uint8_t word[2];
    *count = 1;
    if (!name) return NULL;
    w2c_installPath(path, sizeof(path), ui->install, name);
    FILE *f = fopen(path, "rb");
    if (f && fread(word, 1, 2, f) == 2) *count = word[0] | word[1] << 8;
    return f;
}

/* 7f6f:0e0f: the number of terrain types (1 when the file is missing). */
static int w2c_readRandomTerrainSetCount(W2cUi *ui)
{
    int count;
    FILE *f = open_terrain(ui, &count);
    if (f) fclose(f);
    return count;
}

/* 7f6f:0e5d: the terrain type's text (record + 2), or 0 past the last. */
static int w2c_readRandomTerrainSetName(W2cUi *ui, int index, char text[TERRAIN_RECORD])
{
    int count, ok = 0;
    uint8_t record[TERRAIN_RECORD];
    FILE *f = open_terrain(ui, &count);
    if (!f) return 0;
    if (index < count) {
        ok = 1;
        for (int i = 0; ok && i <= index; ++i) ok = fread(record, 1, sizeof(record), f) == sizeof(record);
    }
    fclose(f);
    if (!ok) return 0;
    memcpy(text, record + 2, TERRAIN_RECORD - 2);
    text[TERRAIN_RECORD - 2] = 0;
    return 1;
}

static void draw_slider(W2cUi *ui, W2cFont *font, const W2cRandomMap *map, int i)
{
    const char *label = w2c_string(&ui->strings, LABEL_GROUP, i);
    int top = LABEL_TOP + i * ROW_STEP;
    char value[16];
    if (label) w2c_uiText(ui, font, LABEL_RIGHT - w2c_textWidth(font, label, (int)strlen(label)), top, label);
    int source = map->chosen[i] ? SOURCE_TOP + map->value[i] * SLIDER_H : SOURCE_RANDOM;
    w2c_uiBlit(ui, w2c_uiPicture(ui, BUTTON_PICTURE), SOURCE_X, source, SLIDER_W, SLIDER_H, SLIDER_X,
               SLIDER_TOP + i * ROW_STEP);
    if (map->chosen[i]) snprintf(value, sizeof(value), formats[i], amounts[i][map->value[i]]);
    else snprintf(value, sizeof(value), "(?)");
    w2c_uiText(ui, font, VALUE_X, top, value);
}

void w2c_randomPanelDraw(W2cUi *ui, const W2cRandomMap *map, int part)
{
    const int *box = part < 0 ? panel_box : part_box[part];
    w2c_uiFill(ui, box[0], box[1], box[2], box[3], 3);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    if (part <= 3)
        for (int i = part < 0 ? 0 : part; i <= (part < 0 ? 3 : part); ++i) draw_slider(ui, font, map, i);
    char text[TERRAIN_RECORD];
    if ((part < 0 || part == W2C_PANEL_TERRAIN) && w2c_readRandomTerrainSetName(ui, map->terrain, text))
        w2c_uiText(ui, font, TEXT_X, TERRAIN_Y, text);
    const char *allies = w2c_string(&ui->strings, ALLIES_GROUP, map->allies);
    if ((part < 0 || part == W2C_PANEL_ALLIES) && allies) w2c_uiText(ui, font, TEXT_X, ALLIES_Y, allies);
}

/* 18a9:05f0: sets the look and draws the button even when unchanged. */
static void w2c_uiRedrawButtonLook(W2cUi *ui, int id, int look)
{
    W2cButton *b = w2c_uiButton(ui, id);
    if (!b) return;
    b->active = 0;
    w2c_uiSetLook(ui, id, look);
}

void w2c_randomPanelButtons(W2cUi *ui, const W2cRandomMap *map)
{
    w2c_uiSetLook(ui, TERRAIN_BUTTON, 1);
    w2c_uiSetLook(ui, ALLIES_BUTTON, 1);
    for (int i = 0; i < 4; ++i) {
        w2c_uiRedrawButtonLook(ui, FIRST_RANDOM + i, map->chosen[i] ? 1 : 0);
        w2c_uiSetLook(ui, FIRST_SLIDER + i, 1);
    }
}

void w2c_randomPanelHide(W2cUi *ui)
{
    w2c_uiHide(ui, TERRAIN_BUTTON);
    w2c_uiHide(ui, ALLIES_BUTTON);
    for (int i = 0; i < 4; ++i) {
        w2c_uiHide(ui, FIRST_RANDOM + i);
        w2c_uiHide(ui, FIRST_SLIDER + i);
    }
}

int w2c_randomPanelAct(W2cUi *ui, W2cRandomMap *map, int id, int x)
{
    if (id == TERRAIN_BUTTON) {                         /* 063a */
        map->terrain = (map->terrain + 1) % w2c_readRandomTerrainSetCount(ui);
        return W2C_PANEL_TERRAIN;
    }
    if (id == ALLIES_BUTTON) {                          /* 0661 */
        map->allies = !map->allies;
        return W2C_PANEL_ALLIES;
    }
    if (id >= FIRST_SLIDER && id < FIRST_SLIDER + 4) {  /* 0512 */
        int i = id - FIRST_SLIDER;
        if (map->chosen[i]) map->value[i] = (x - SLIDER_X) * 7 / SLIDER_W;
        else map->chosen[i] = 1;
        return i;
    }
    if (id >= FIRST_RANDOM && id < FIRST_RANDOM + 4) {  /* 0571 */
        map->chosen[id - FIRST_RANDOM] = 0;
        return id - FIRST_RANDOM;
    }
    return -2;
}
