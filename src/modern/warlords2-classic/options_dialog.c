#include "dialog_draw.h"
#include "game_dialogs.h"
#include "fe_logic.h"
#include <string.h>

/* Game Options, the setup screen's Edit Options (WARLORD2.EXE 1.02a
 * 7ba0:0cf9 -> 12a7). Dialog 4 with JOIN.DAT screen 4: buttons 159-168 the
 * ten options, 169-171 the presets, 172 Done. */

enum {
    SCREEN_OPTIONS = 4, FIRST_OPTION = 159, FIRST_OPTION_111 = 161,
    TITLE_GROUP = 8, AFFECTING_GROUP = 9, NOT_AFFECTING_GROUP = 10, LABEL_GROUP = 4, NEUTRAL_GROUP = 5,
    AFFECTING = 6   /* the first six options affect the difficulty rating */
};

static const char *string(W2cUi *ui, int group, int index)
{
    const char *s = w2c_string(&ui->strings, group, index);
    return s ? s : "";
}

/* 12cf: the title, the two headings with their lines (first opening only),
 * then option `only`'s value, or with -1 every label and value. */
static void w2c_drawGameOptionsDialog(W2cUi *ui, W2cNewGame *game, int only, int titles)
{
    int later = ui->edition == W2C_CLASSIC_111;
    int affecting = AFFECTING + later;
    if (only < 0 && titles) {
        w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE36, 15, 0, 3), 320, 55, string(ui, TITLE_GROUP + later, 0));
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
        w2c_drawHline(ui, 160, 111, 320, 15);
        w2c_drawHline(ui, 160, 250, 320, 15);
        w2c_drawHline(ui, 161, 112, 320, 0);
        w2c_drawHline(ui, 161, 251, 320, 0);
        const char *above = string(ui, AFFECTING_GROUP + later, 0), *below = string(ui, NOT_AFFECTING_GROUP + later, 0);
        int wa = w2c_textWidth(font, above, (int)strlen(above));
        int wb = w2c_textWidth(font, below, (int)strlen(below));
        w2c_uiFill(ui, 320 - wa / 2 - 4, 111, wa + 8, 2, 3);
        w2c_uiFill(ui, 320 - wb / 2 - 4, 250, wb + 8, 2, 3);
        w2c_uiTextCentred(ui, font, 320, 104, above);
        w2c_uiTextCentred(ui, font, 320, 243, below);
    }
    int first = only < 0 ? 0 : only, last = only < 0 ? w2c_optionWordCount(ui->edition) - 1 : only;
    for (int i = first; i <= last; ++i) {
        int slot = w2c_optionIndex(ui->edition, i);
        int k = i < affecting ? i : i - affecting;
        int x = k % 2 ? 320 : 128, y = (k / 2) * (later ? 26 : 30) + (i < affecting ? 0x83 : 0x10e);
        if (only < 0)
            w2c_uiText(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3), x, y, string(ui, LABEL_GROUP, i));
        w2c_dialogRestore(ui, x + 8, y - 50, slot == W2C_OPT_RAZING ? 96 : 56, 20);
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 7, 0, 3);
        const char *value;
        int setting = game->options[slot];
        if (slot == W2C_OPT_NEUTRAL_CITIES) value = string(ui, NEUTRAL_GROUP, setting);
        else if (slot == W2C_OPT_RAZING) value = string(ui, 6, setting == 15 ? 2 : setting);
        else if (slot == W2C_OPT_VIEW_PRODUCTION) value = setting ? "Off" : "On";
        else value = setting ? "On" : "Off";
        w2c_uiText(ui, font, x + 128, y, value);
    }
    if (only < affecting) w2c_setupRating(ui, game);  /* 7ba0:0bb0, under the dialog */
}

/* 15d2: the options normal, a preset pressed while it is what is set. */
static void w2c_setGameOptionsLooks(W2cUi *ui, const W2cNewGame *game)
{
    int first = ui->edition == W2C_CLASSIC_111 ? FIRST_OPTION_111 : FIRST_OPTION;
    int preset = first + w2c_optionWordCount(ui->edition);
    for (int i = first; i < preset; ++i) w2c_uiSetLook(ui, i, 1);
    for (int p = 0; p < 3; ++p) w2c_uiSetLook(ui, preset + p, w2c_setupPresetMatch(game, p, ui->edition) ? 0 : 1);
    w2c_uiSetLook(ui, preset + 3, 1);
}

W2cScreenResult w2c_runGameOptions(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game)
{
    if (!w2c_dialogOpen(ui, W2C_DIALOG_SETUP)) return W2C_SCREEN_MISSING;
    w2c_drawGameOptionsDialog(ui, game, -1, 1);
    if (!w2c_uiUseScreen(ui, SCREEN_OPTIONS)) {
        w2c_dialogClose(ui);
        return W2C_SCREEN_MISSING;
    }
    w2c_setGameOptionsLooks(ui, game);
    int first = ui->edition == W2C_CLASSIC_111 ? FIRST_OPTION_111 : FIRST_OPTION;
    int preset = first + w2c_optionWordCount(ui->edition), done = preset + 3;
    w2c_drawDefaultFrame(ui, done);
    for (;;) {
        int id = w2c_dialogNextButton(ui, bar, done, done);
        if (id == W2C_DIALOG_CLOSED) return W2C_SCREEN_CLOSED;
        if (id >= first && id < preset) {
            int word = id - first, slot = w2c_optionIndex(ui->edition, word);
            int16_t value = game->options[slot];
            if (slot == W2C_OPT_NEUTRAL_CITIES) value = (int16_t)((value + 1) % 3);
            else if (slot == W2C_OPT_RAZING) value = value == 15 ? 1 : value == 1 ? 0 : 15;
            else value = !value;
            game->options[slot] = value;
            w2c_drawGameOptionsDialog(ui, game, word, 0);
            w2c_setGameOptionsLooks(ui, game);
        } else if (id >= preset && id < done) {
            w2c_applySetupPreset(game, id - preset, ui->edition);
            w2c_drawGameOptionsDialog(ui, game, -1, 0);
            w2c_setGameOptionsLooks(ui, game);
        } else if (id == done) {
            /* 16cb; the setup screen redraws itself (7ba0:0000, 0bb0). */
            w2c_dialogClose(ui);
            return W2C_SCREEN_DONE;
        }
    }
}
