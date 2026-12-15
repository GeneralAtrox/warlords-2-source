#include "load_game.h"
#include <stdio.h>
#include <string.h>

#include "dialog_kit.h"

enum { LOAD_GROUP = 0x2f, SAVE_FILES = 0x1c, RECORD = 84 };

/* DS 0x128e: the list position Load Game opens on, kept between showings. */
static int last_position;

int w2c_loadSavedGame(W2cUi *ui, W2cNewGame *game, int slot)
{
    char path[600];
    w2c_installPath(path, sizeof(path), ui->saves, w2c_getFileString(&ui->text, SAVE_FILES, (int16_t)slot));
    return w2c_loadSavedFile(game, path, slot);
}

int w2c_loadSavedFile(W2cNewGame *game, const char *path, int slot)
{
    uint8_t record[RECORD];
    FILE *f = fopen(path, "rb");
    int ok = f && fread(record, 1, RECORD, f) == RECORD &&
             fread(game->scenario_data, 1, W2C_SCENARIO_BYTES, f) == W2C_SCENARIO_BYTES;
    if (f) fclose(f);
    if (!ok) return 0;
    w2c_parseScenario(record, &game->record);
    game->random_map = 0;
    w2c_newGameAdopt(game);
    game->from_save = 1;
    game->save_slot = slot;
    snprintf(game->save_path, sizeof(game->save_path), "%s", path);
    return 1;
}

W2cScreenResult w2c_loadGameChosen(W2cUi *ui, W2cNewGame *game, int position)
{
    last_position = position;
    if (!w2c_loadSavedGame(ui, game, position)) {
        fprintf(stderr, "Cannot read saved game %d in %s.\n", position, ui->saves);
        return W2C_SCREEN_MISSING;
    }
    return W2C_SCREEN_START_GAME;
}

W2cScreenResult w2c_runLoadGame(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game)
{
    W2cSlots slots;
    char names[W2C_SLOTS][W2C_PICK_NAME];
    int count = 0;
    w2c_readSavedGameNames(ui->saves, &slots);
    for (int slot = 0; slot < W2C_SLOTS; ++slot)
        if (slots.used[slot]) snprintf(names[count++], W2C_PICK_NAME, "%s", slots.names[slot]);
    int used = w2c_countUsedSlots(&slots);
    printf("Load Game lists %d saved game%s:", used, used == 1 ? "" : "s");
    for (int i = 0; i < count; ++i) printf(" \"%s\"", names[i]);
    printf("\n");
    int k = w2c_listPicker(ui, bar, w2c_getString(&ui->text, LOAD_GROUP, 0), names, count, last_position);
    if (k == W2C_PICK_CLOSED) return W2C_SCREEN_CLOSED;
    if (k < 0) return W2C_SCREEN_DONE;
    return w2c_loadGameChosen(ui, game, k);
}
