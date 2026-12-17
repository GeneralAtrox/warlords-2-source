#ifndef WARLORDS2_CLASSIC_UI_DATA_H
#define WARLORDS2_CLASSIC_UI_DATA_H

#include "fe_logic.h"
#include <stddef.h>
#include <stdint.h>

/* Classic's front-end data files, read as WARLORD2.EXE reads them:
 * DATA\STRING.DAT, FILE.DAT and ERROR.DAT (7ecb:03a0), AREA.DAT, BUTTON.DAT
 * and JOIN.DAT (79fa:02cd), SCENARIO.DAT (7f77:06c8), OPTIONS.DAT
 * (7bab:223b) and the save and map slot lists SAVEINFO.DAT and MAPINFO.DAT
 * (7721:0e5f). See docs/STARTSCREEN.md. */

/* A string table: a header of {u16 group offset, u16 count}, each group a
 * list of u16 offsets of NUL-terminated strings. */
typedef struct {
    uint8_t *data;
    size_t size;
} W2cStrings;

int w2c_loadStrings(W2cStrings *table, const char *install, const char *name);
void w2c_freeStrings(W2cStrings *table);
/* NULL when the group or index is out of range. */
const char *w2c_string(const W2cStrings *table, int group, int index);

enum { W2C_MAX_SETS = 40 };

typedef struct {
    int id, enabled, x, y, w, h;
} W2cArea;

typedef struct {
    int id, mask, count;
    W2cArea *areas;
} W2cAreaSet;

/* Looks: 0 pressed, 1 normal, 2 disabled; src gives the picture rectangle
 * of each look. active is the record's byte 5: 0 for a hidden button. */
typedef struct {
    int id, value, look, active, x, y, w, h;
    int src[3][2];
    int picture;
} W2cButton;

typedef struct {
    int id, count;
    W2cButton *buttons;
} W2cButtonSet;

typedef struct {
    int screen, button_set, area_set;
} W2cJoin;

typedef struct {
    W2cAreaSet areas[W2C_MAX_SETS];
    int area_sets;
    W2cButtonSet buttons[W2C_MAX_SETS];
    int button_sets;
    W2cJoin joins[W2C_MAX_SETS];
    int join_count;
} W2cUiData;

int w2c_loadUiData(W2cUiData *data, const char *install);
void w2c_freeUiData(W2cUiData *data);
/* The button and area sets JOIN.DAT gives a screen; NULL if absent. */
const W2cButtonSet *w2c_screenButtons(const W2cUiData *data, int screen);
const W2cAreaSet *w2c_screenAreas(const W2cUiData *data, int screen);

/* One 84-byte SCENARIO.DAT record. */
typedef struct {
    char name[21], folder[9], description[31], scenario[9], picture[9];
    int unknown_3a, cities, ruins, players;  /* the chooser shows the last three */
} W2cScenario;

/* One record's fields from its 84 bytes (SCENARIO.DAT, and a save's start). */
void w2c_parseScenario(const uint8_t record[84], W2cScenario *scenario);
/* Returns 0 past the last record. */
int w2c_readScenario(const char *install, int index, W2cScenario *scenario);

/* The ten game options, in OPTIONS.DAT order. */
int w2c_readOptions(const char *install, W2cSearchEdition edition, int16_t *options);

/* The ten save (or map) slots: per slot a flag byte ('1' used), two digits
 * of length n and n + 1 bytes of which the first n - 1 are the name, '_'
 * standing for a space. */
enum { W2C_SLOTS = 10, W2C_SLOT_NAME = 15 };
typedef struct {
    uint8_t used[W2C_SLOTS];               /* DS 0x4712 (maps 0x4672) */
    char names[W2C_SLOTS][W2C_SLOT_NAME];  /* DS 0x471c (maps 0x467c) */
} W2cSlots;
/* 7721:0e5f (DATA\SAVEINFO.DAT) and 7721:1029 (DATA\MAPINFO.DAT) under root.
 * Returns 0 if the file can't be read (every slot then empty). */
int w2c_readSavedGameNames(const char *root, W2cSlots *slots);
int w2c_readSavedMapNames(const char *root, W2cSlots *slots);
/* 7721:0e25: how many slots are marked used. */
int w2c_countUsedSlots(const W2cSlots *slots);

/* Slots marked used in SAVEINFO.DAT (or MAPINFO.DAT) whose file SAVE\SAVEn.DAT
 * (or SAVE\RMAPn.DAT) exists, as 7721:0e4a and 0e67 count them. */
int w2c_countSavedGames(const char *install);
int w2c_countSavedMaps(const char *install);

/* A file inside the install, with DOS backslashes turned into slashes. */
void w2c_installPath(char *out, size_t size, const char *install, const char *relative);

#endif
