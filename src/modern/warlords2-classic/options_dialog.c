#include "dialog_draw.h"
#include "game_dialogs.h"
#include <string.h>

/* Game Options, the setup screen's Edit Options (WARLORD2.EXE 1.02a
 * 7ba0:0cf9 -> 12a7). Dialog 4 with JOIN.DAT screen 4: buttons 159-168 the
 * ten options, 169-171 the presets, 172 Done. */

enum {
    SCREEN_OPTIONS = 4, FIRST_OPTION = 159, FIRST_PRESET = 169, DONE = 172,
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
static void options_draw(W2cUi *ui, W2cNewGame *game, int only, int titles)
{
    if (only < 0 && titles) {
        w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE36, 15, 0, 3), 320, 55, string(ui, TITLE_GROUP, 0));
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
        w2c_drawHline(ui, 160, 111, 320, 15);
        w2c_drawHline(ui, 160, 250, 320, 15);
        w2c_drawHline(ui, 161, 112, 320, 0);
        w2c_drawHline(ui, 161, 251, 320, 0);
        const char *above = string(ui, AFFECTING_GROUP, 0), *below = string(ui, NOT_AFFECTING_GROUP, 0);
        int wa = w2c_textWidth(font, above, (int)strlen(above));
        int wb = w2c_textWidth(font, below, (int)strlen(below));
        w2c_uiFill(ui, 320 - wa / 2 - 4, 111, wa + 8, 2, 3);
        w2c_uiFill(ui, 320 - wb / 2 - 4, 250, wb + 8, 2, 3);
        w2c_uiTextCentred(ui, font, 320, 104, above);
        w2c_uiTextCentred(ui, font, 320, 243, below);
    }
    int first = only < 0 ? 0 : only, last = only < 0 ? W2C_GAME_OPTIONS - 1 : only;
    for (int i = first; i <= last; ++i) {
        /* Two columns at x 128 and 320; rows 30 apart from y 131 (the six
         * that affect the rating) and from y 270 (the other four). */
        int k = i < AFFECTING ? i : i - AFFECTING;
        int x = k % 2 ? 320 : 128, y = (k / 2) * 30 + (i < AFFECTING ? 0x83 : 0x10e);
        if (only < 0)
            w2c_uiText(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3), x, y, string(ui, LABEL_GROUP, i));
        w2c_dialogRestore(ui, x + 8, y - 50, 56, 20);
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 7, 0, 3);
        const char *value;
        if (i == W2C_OPT_NEUTRAL_CITIES) value = string(ui, NEUTRAL_GROUP, game->options[i]);
        else if (i == W2C_OPT_VIEW_PRODUCTION) value = game->options[i] ? "Off" : "On";  /* DS 25c7 / 25cb */
        else value = game->options[i] ? "On" : "Off";                                    /* DS 25ce / 25d1 */
        w2c_uiText(ui, font, x + 128, y, value);
    }
    if (only < 0 || only < AFFECTING) w2c_setupRating(ui, game);  /* 7ba0:0bb0, under the dialog */
}

/* 15d2: the options normal, a preset pressed while it is what is set. */
static void options_set_looks(W2cUi *ui, const W2cNewGame *game)
{
    for (int i = 0; i < W2C_GAME_OPTIONS; ++i) w2c_uiSetLook(ui, FIRST_OPTION + i, 1);
    for (int p = 0; p < 3; ++p) w2c_uiSetLook(ui, FIRST_PRESET + p, w2c_setupPresetMatch(game, p) ? 0 : 1);
    w2c_uiSetLook(ui, DONE, 1);
}

W2cScreenResult w2c_runGameOptions(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game)
{
    if (!w2c_dialogOpen(ui, W2C_DIALOG_SETUP)) return W2C_SCREEN_MISSING;
    options_draw(ui, game, -1, 1);
    if (!w2c_uiUseScreen(ui, SCREEN_OPTIONS)) {
        w2c_dialogClose(ui);
        return W2C_SCREEN_MISSING;
    }
    options_set_looks(ui, game);
    w2c_drawDefaultFrame(ui, DONE);
    for (;;) {
        int id = w2c_dialogNextButton(ui, bar, DONE, DONE);
        if (id == W2C_DIALOG_CLOSED) return W2C_SCREEN_CLOSED;
        if (id >= FIRST_OPTION && id < FIRST_OPTION + W2C_GAME_OPTIONS) {
            /* 1655: neutral cities cycles Average, Strong, Active; the
             * others switch. */
            int i = id - FIRST_OPTION;
            game->options[i] = (int16_t)(i == W2C_OPT_NEUTRAL_CITIES ? (game->options[i] + 1) % 3 : !game->options[i]);
            options_draw(ui, game, i, 0);
            options_set_looks(ui, game);
        } else if (id >= FIRST_PRESET && id < FIRST_PRESET + 3) {
            for (int i = 0; i < AFFECTING; ++i) game->options[i] = w2c_optionPresets[id - FIRST_PRESET][i];  /* 1699 */
            options_draw(ui, game, -1, 0);
            options_set_looks(ui, game);
        } else if (id == DONE) {
            /* 16cb; the setup screen redraws itself (7ba0:0000, 0bb0). */
            w2c_dialogClose(ui);
            return W2C_SCREEN_DONE;
        }
    }
}
