#include "save_map_resign_dialog.h"
#include "save_game_writer.h"
#include "lane4_calls.h"
#include <string.h>

#define CALL_MAP_NAME_TYPED 0x307f00a7u
#define CALL_SAVE_MAP_SLOT 0x307f00a2u
#define CALL_LOAD_MAP_SLOT 0x307f009du
#define CALL_BACK_TO_GAME 0x30140057u

enum { MAP_NAMES = 10, NAME_BYTES = 15, ROW_TEXTS = 14, ROW_BYTES = 32, ROW_VALUES = 0x3ce };

/* The scenario block here starts at 3c04:0x110, the armies at 2e1d:0x8880. */
enum { SIDE = 0, FOG_ON = 0x14, ARMY_COUNT = 0x71, CITY_COUNT = 0x146b, CITIES = 0x146d, CITY_BYTES = 65,
    ARMY_BYTES = 22, HERO = 28, LAYER_WIDTH = 112, LAYER_HEIGHT = 156 };

void w2c_writeSavedMapNames(const uint8_t *maps, uint8_t *work)
{
    w2c_writeSlotNames(5, maps, work);
}

void w2c_saveTempRandomMap(void)
{
    W2C_CALL(w2c_l4SaveGame)(0, 1, W2C_CALL(w2c_l4FileText)(0x1b, 0));
}

static void set_row(uint8_t *picker, int row, int slot, const uint8_t *maps)
{
    l4_put(picker, ROW_VALUES + 2 * row, slot);
    strcpy((char *)picker + ROW_TEXTS + ROW_BYTES * row, (const char *)maps + MAP_NAMES + NAME_BYTES * slot);
}

void w2c_openSaveRandomMapPicker(const uint8_t *scenario, const uint8_t *on_start, uint8_t *picker, const uint8_t *maps)
{
    if (l4_word(scenario, 16) || !l4_word(scenario, 0) || l4_word(on_start, 0)) return;
    l4_put(picker, 0, 10);
    for (int i = 0; i < 10; ++i) set_row(picker, i, i, maps);
    W2C_CALL(w2c_l4ListPicker)(CALL_SAVE_MAP_SLOT, W2C_CALL(w2c_l4Text)(0x30, 0), 0);
}

void w2c_openLoadRandomMapPicker(uint8_t *picker, const uint8_t *maps, const uint8_t *last)
{
    int rows = 0;
    for (int i = 0; i < 10; ++i)
        if (maps[i]) set_row(picker, rows++, i, maps);
    l4_put(picker, 0, rows);
    W2C_CALL(w2c_l4ListPicker)(CALL_LOAD_MAP_SLOT, W2C_CALL(w2c_l4Text)(0x31, 0), l4_word(last, 0));
}

/* Back to where the map dialogs were opened from: start screen, game or setup screen. */
static void go_back(const uint8_t *on_start, const uint8_t *playing)
{
    if (l4_word(on_start, 0)) W2C_CALL(w2c_l4OpenStart)(0);
    else if (l4_word(playing, 0)) W2C_CALL(w2c_l4RunGame)(0, 0);
    else W2C_CALL(w2c_l4OpenSetup)(0, 0, 0, 1);
}

void w2c_loadChosenRandomMap(uint8_t *on_start, uint8_t *playing, int16_t slot, uint8_t *slots, const uint8_t *side)
{
    if (slot == -1) {
        go_back(on_start, playing);
        return;
    }
    l4_put(slots, 0, slot);
    l4_put(slots, 4, slot);
    W2C_CALL(w2c_l4LoadGame)(slot, 0, 1);
    uint32_t work_file = W2C_CALL(w2c_l4FileText)(0x1b, 0);
    W2C_CALL(w2c_l4CopyFile)(W2C_CALL(w2c_l4FileText)(0x1a, slot), work_file);
    W2C_CALL(w2c_l4CountCities)();
    W2C_CALL(w2c_l4ComputeUpkeep)();
    W2C_CALL(w2c_l4RecalcIncome)();
    W2C_CALL(w2c_l4SetTerrain)(l4_word(side, 0), 1);
    W2C_CALL(w2c_l4OpenSetup)(0, 1, 0, 1);
    l4_put(on_start, 0, 0);
    l4_put(playing, 0, 0);
    W2C_CALL(w2c_l4ClearBeacon)();
    W2C_CALL(w2c_l4PlayCue)(0);
}

void w2c_promptSaveRandomMapName(const uint8_t *on_start, const uint8_t *playing, int16_t slot, uint8_t *slots,
    const uint8_t *maps)
{
    if (slot == -1) {
        go_back(on_start, playing);
        return;
    }
    l4_put(slots, 0, slot);
    l4_put(slots, 4, slot);
    uint32_t third = W2C_CALL(w2c_l4Text)(0x30, 2), second = W2C_CALL(w2c_l4Text)(0x30, 1);
    W2C_CALL(w2c_l4TextPrompt)(W2C_CALL(w2c_l4Text)(0x30, 0), second, third, maps + MAP_NAMES + NAME_BYTES * slot,
        CALL_MAP_NAME_TYPED, CALL_BACK_TO_GAME, 1, NAME_BYTES, 160);
}

void w2c_commitSavedRandomMap(const uint8_t *on_start, const uint8_t *playing, uint32_t name, const uint8_t *slots,
    uint8_t *maps, uint8_t *work)
{
    int16_t slot = l4_word(slots, 0);
    maps[slot] = 1;
    W2C_CALL(w2c_l4StrCopy)(maps + MAP_NAMES + NAME_BYTES * slot, name);
    W2C_CALL(w2c_l4WriteMapNames)();
    W2C_CALL(w2c_l4StrCopy)(work, W2C_CALL(w2c_l4FileText)(0x1a, slot));
    W2C_CALL(w2c_l4StrCopy)(work + 40, W2C_CALL(w2c_l4FileText)(0x1b, 0));
    W2C_CALL(w2c_l4CopyPath)(work + 40, work);
    go_back(on_start, playing);
    memset(work, 0, 80);
}

void w2c_openResignSideDialog(const uint8_t *side, const uint8_t *cities, uint8_t *menu_locked)
{
    static const uint8_t line_y[4] = {0x5c, 0x8c, 0xa0, 0xb4};
    if (!l4_word(cities, 2 * l4_word(side, 0))) return;
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4DialogOpen)(1);
    for (int16_t i = 0; i < 4; ++i) {
        if (i < 2) W2C_CALL(w2c_l4Font)(1 + i, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(320, line_y[i], W2C_CALL(w2c_l4Text)(0xa5, i));
    }
    W2C_CALL(w2c_l4UseScreen)(0x21);
    for (int16_t button = 0x1e7; button <= 0x1e9; ++button) W2C_CALL(w2c_l4SetLook)(button, 1);
}

static void farewell(void)
{
    for (int16_t i = 6; i <= 8; ++i) W2C_CALL(w2c_l4WaitBoxOne)(W2C_CALL(w2c_l4Text)(0xa5, i));
    uint32_t second = W2C_CALL(w2c_l4Text)(0xa5, 10);
    W2C_CALL(w2c_l4WaitBoxTwo)(W2C_CALL(w2c_l4Text)(0xa5, 9), second);
    W2C_CALL(w2c_l4DrawTactical)();
}

void w2c_executeResignSideOption(int16_t choice, uint8_t *menu_locked, const uint8_t *scenario, const uint8_t *armies,
    uint8_t *overlay, uint8_t *marks)
{
    int side = l4_word(scenario, SIDE);
    W2C_CALL(w2c_l4DialogClose)();
    l4_put(menu_locked, 0, 0);
    if (!choice) farewell();
    for (int i = 0; i < l4_word(scenario, CITY_COUNT); ++i) {
        const uint8_t *city = scenario + CITIES + CITY_BYTES * i;
        if ((int8_t)city[21] == side) W2C_CALL(w2c_l4MakeRuins)(l4_word(city, 0), l4_word(city, 2), 0);
    }
    for (int i = l4_word(scenario, ARMY_COUNT) - 1; i >= 0; --i) {
        const uint8_t *army = armies + ARMY_BYTES * i;
        uint32_t place = 0x1e1d8880u + ARMY_BYTES * (uint32_t)i;
        if ((int8_t)army[5] != side) continue;
        if (army[4] == HERO) W2C_CALL(w2c_l4DropItems)(place, l4_word(army, 0), l4_word(army, 2));
        W2C_CALL(w2c_l4ReleaseArmy)(place);
    }
    if (l4_word(scenario, FOG_ON)) {
        for (int i = 0; i < LAYER_WIDTH * LAYER_HEIGHT; ++i) overlay[i] |= 0x20;
        W2C_CALL(w2c_l4RebuildFog)((int16_t)side);
    }
    memset(marks, 0, 40);
    W2C_CALL(w2c_l4RefreshOwners)();
    W2C_CALL(w2c_l4ClearBeacon)();
    W2C_CALL(w2c_l4RedrawGame)(1, 1, 1);
    if (choice == 1) {
        uint32_t second = W2C_CALL(w2c_l4Text)(0xa5, 5);
        W2C_CALL(w2c_l4WaitBoxTwo)(W2C_CALL(w2c_l4Text)(0xa5, 4), second);
    }
}

void w2c_cancelResignSideDialog(uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4DialogClose)();
    l4_put(menu_locked, 0, 0);
    W2C_CALL(w2c_l4RedrawGame)(1, 1, 1);
}
