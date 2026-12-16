#include "save_game_dialog.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

/* Button callbacks, as the overlay manager's entry addresses the dialogs get. */
#define CALL_QUIT_YES 0x307f007au
#define CALL_NEW_GAME_YES 0x307f007fu
#define CALL_NAME_TYPED 0x307f0084u
#define CALL_SAVE_SLOT 0x307f008eu
#define CALL_BACK_TO_GAME 0x30140057u

enum { GAME_NAMES = 10, NAME_BYTES = 15, ROW_TEXTS = 14, ROW_BYTES = 32, ROW_VALUES = 0x3ce };

void w2c_readScenarioHeaderRecord(int16_t scenario, uint8_t *header, uint8_t *path)
{
    W2C_CALL(w2c_l4ScenarioPath)(scenario, 1, path);
    int16_t file = W2C_CALL(w2c_l4OpenPath)(path, 2);
    if (file < 0) return;
    W2C_CALL(w2c_l4ReadInto)(file, header, 103);
    W2C_CALL(w2c_l4Close)(file);
}

/* A yes-or-no question of five lines, the texts of one STRING.DAT group. */
static void ask(int16_t group, uint32_t yes)
{
    uint32_t line[5];
    for (int16_t i = 4; i >= 0; --i) line[i] = W2C_CALL(w2c_l4Text)(group, i);
    W2C_CALL(w2c_l4MessageBox)(line[0], line[1], line[2], line[3], line[4], yes, CALL_BACK_TO_GAME);
}

void w2c_confirmQuitWarlords(const uint8_t *playing)
{
    if (!l4_word(playing, 0)) W2C_CALL(w2c_l4ExitWithSplash)();
    ask(0x2c, CALL_QUIT_YES);
}

void w2c_exitToDosWithSplash(void)
{
    W2C_CALL(w2c_l4PlaySpeech)(4);
    W2C_CALL(w2c_l4ExitToDos)();
}

void w2c_openAboutVersionDialog(const uint8_t *version, uint8_t *work)
{
    uint8_t *line = &work[16];
    W2C_CALL(w2c_l4MemoryTrim)();
    W2C_CALL(w2c_l4MemoryUse)(work, work + 4, work + 8);
    for (int16_t i = 0; i < 3; ++i)
        W2C_CALL(w2c_l4FormatLong)(line + 80 * i, W2C_CALL(w2c_l4Text)(0x8b, 4 + i), l4_long(work, 4 * i) / 1000);
    W2C_CALL(w2c_l4DialogOpen)(0x17);
    uint32_t third = W2C_CALL(w2c_l4Text)(0x8b, 3), second = W2C_CALL(w2c_l4Text)(0x8b, 1);
    uint32_t title = W2C_CALL(w2c_l4Text)(0x8b, 0);
    W2C_CALL(w2c_l4SevenLines)(title, second, version, third, line, line + 80, line + 160);
    W2C_CALL(w2c_l4WaitBoxOne)(0);
    W2C_CALL(w2c_l4DialogClose)();
    memset(work, 0, 256);
}

void w2c_confirmStartNewGame(void)
{
    ask(0x2d, CALL_NEW_GAME_YES);
}

void w2c_resetWorldForNewGame(uint8_t *playing, uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4FreeCityPicture)();
    for (uint32_t army = 0; army < 1000; ++army) W2C_CALL(w2c_l4ReleaseArmy)(0x1e1d8880u + 22 * army);
    W2C_CALL(w2c_l4RefreshOwners)();
    W2C_CALL(w2c_l4InvalidateMap)();
    W2C_CALL(w2c_l4DirtyTactical)();
    W2C_CALL(w2c_l4FreeBoxSave)();
    W2C_CALL(w2c_l4InitSeen)();
    l4_put(playing, 0, 0);
    l4_put(menu_locked, 0, 0);
    W2C_CALL(w2c_l4ClearBeacon)();
    W2C_CALL(w2c_l4OpenStart)(1);
    W2C_CALL(w2c_l4InitComputers)();
}

void w2c_openSaveGamePicker(uint8_t *picker, const uint8_t *games, const uint8_t *last)
{
    l4_put(picker, 0, 10);
    for (int i = 0; i < 10; ++i) {
        l4_put(picker, ROW_VALUES + 2 * i, i);
        strcpy((char *)picker + ROW_TEXTS + ROW_BYTES * i, (const char *)games + GAME_NAMES + NAME_BYTES * i);
    }
    W2C_CALL(w2c_l4ListPicker)(CALL_SAVE_SLOT, W2C_CALL(w2c_l4Text)(0x2e, 0), l4_word(last, 0));
}

void w2c_promptSaveGameName(int16_t slot, uint8_t *slots, const uint8_t *games)
{
    if (slot < 0) {
        W2C_CALL(w2c_l4RunGame)(0, 0);
        return;
    }
    l4_put(slots, 0, slot);
    l4_put(slots, 2, slot);
    uint32_t third = W2C_CALL(w2c_l4Text)(0x2e, 2), second = W2C_CALL(w2c_l4Text)(0x2e, 1);
    W2C_CALL(w2c_l4TextPrompt)(W2C_CALL(w2c_l4Text)(0x2e, 0), second, third, games + GAME_NAMES + NAME_BYTES * slot,
        CALL_NAME_TYPED, CALL_BACK_TO_GAME, 1, NAME_BYTES, 160);
}

void w2c_quickSaveGameToSlot(uint32_t name, int16_t slot, uint8_t *slots)
{
    l4_put(slots, 0, slot);
    W2C_CALL(w2c_l4SaveGame)(name, 0, 0);
}

void w2c_confirmSaveGameAndResume(uint32_t name)
{
    W2C_CALL(w2c_l4SaveGame)(name, 0, 0);
    W2C_CALL(w2c_l4RunGame)(0, 0);
}
