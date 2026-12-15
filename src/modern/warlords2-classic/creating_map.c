#include "creating_map.h"
#include "scenario_load.h"
#include "setup_draw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Dialog 0x17 (DS 06a8 rectangle, 0638 point): the scroll at (160, 55),
 * 336 by 347; 54b4:0000 keeps the screen from 16 left of it to 16 right and
 * from 1 above to 3 below. */
enum {
    SCROLL_X = 160, SCROLL_Y = 55, SCROLL_W = 336, SCROLL_H = 347,
    SAVE_X = SCROLL_X - 16, SAVE_Y = SCROLL_Y - 1, SAVE_W = SCROLL_W + 32, SAVE_H = SCROLL_H + 4,
    TEXT_X = 0x148, BAR_X = 0xe8, BAR_Y = 0xff, BAR_W = 0xc0, BAR_H = 0x19,
    LOADING_GROUP = 0x87, CREATING_GROUP = 0x89, MAP_COLUMNS = 0x70
};

/* Pacing: the original runs as fast as the machine reads and computes; these
 * keep each stage on screen about as long as in DOSBox. 7ecb:0000(10) after
 * loading is the original's own wait of ten BIOS ticks. */
static const double STEP_MS = 90, COLUMN_MS = 11, TICK_MS = 54.925;

int w2c_uiWait(W2cUi *ui, double ms)
{
    double until = w2_screenMillis(ui->screen) + ms;
    W2Event e;
    while (w2_screenMillis(ui->screen) < until)
        if (w2c_uiNextEvent(ui, &e) == W2_EVENT_CLOSED) return 0;
    return 1;
}

/* 54b4:0727 (54f6:070b): a piece of the scroll picture put back, in screen
 * coordinates. */
static void restore(W2cUi *ui, int x, int y, int w, int h)
{
    w2c_setupPicture(ui, W2C_PIC_SCROLL, x - SCROLL_X, y - SCROLL_Y, w, h, x, y);
}

/* 8065:1471 for a dialog other than 0xd: strings 1 to 6 of the group
 * centred on x 328 from y 161, 20 apart; string 0 (the title) is not shown. */
static void texts(W2cUi *ui, int group)
{
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 0, 7, 1);
    for (int i = 1; i <= 6; ++i) {
        const char *s = w2c_string(&ui->strings, group, i);
        if (s && *s) w2c_uiTextCentred(ui, font, TEXT_X, 0xa1 + 20 * (i - 1), s);
    }
}

/* 4bab:01b5: the bar's black outline. */
static void outline(W2cUi *ui)
{
    w2c_drawOutline(ui, BAR_X, BAR_Y, BAR_W, BAR_H, 0);
}

/* random_map_progress (1.02a 4bab:01ff): RMAPBAR.PCK as far as the
 * percentage reaches, then "N%" over a cleared piece of scroll. */
static void progress(W2cUi *ui, int percent)
{
    char text[16];
    int width = (percent + 10) / 10 * 16 + 16;
    w2c_setupPictureKeyed(ui, W2C_PIC_RMAPBAR, 0, 0, width, 0x15, BAR_X, 0x101);
    restore(ui, 0x128, 0xed, 0x40, 0x11);
    snprintf(text, sizeof(text), "%d%%", percent);
    w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, 0, 7, 1), TEXT_X, 0xed, text);
}

static int step(W2cUi *ui, int percent, double ms)
{
    progress(ui, percent);
    return w2c_uiWait(ui, ms);
}

/* 8344:234b with the dialog already up: the text area put back, the new
 * text, and 10% for each tenth of the 112 columns of the strategic map. */
static int creating(W2cUi *ui)
{
    restore(ui, 0xc8, 0xaf, 0xf8, 0x69);
    texts(ui, CREATING_GROUP);
    outline(ui);
    if (!step(ui, 0, COLUMN_MS)) return 0;
    for (int column = 0, shown = 0; column < MAP_COLUMNS; ++column) {
        if (column * 10 / MAP_COLUMNS > shown) progress(ui, ++shown * 10);
        if (!w2c_uiWait(ui, COLUMN_MS)) return 0;
    }
    return 1;
}

W2cScreenResult w2c_runCreatingMap(W2cUi *ui, W2cNewGame *game)
{
    uint8_t *saved = malloc((size_t)SAVE_W * SAVE_H);
    if (!saved) return W2C_SCREEN_MISSING;
    for (int y = 0; y < SAVE_H; ++y)
        memcpy(saved + (size_t)y * SAVE_W, ui->scene + (SAVE_Y + y) * W2_SCREEN_WIDTH + SAVE_X, SAVE_W);
    w2c_setupPictureKeyed(ui, W2C_PIC_SCROLL, 0, 0, SCROLL_W, SCROLL_H, SCROLL_X, SCROLL_Y);

    W2cScreenResult result = W2C_SCREEN_CLOSED;
    texts(ui, LOADING_GROUP);
    outline(ui);
    if (!step(ui, 0, STEP_MS)) goto done;
    result = W2C_SCREEN_MISSING;
    if (!w2c_scnRead(ui->install, game)) goto done;
    result = W2C_SCREEN_CLOSED;
    if (!step(ui, 20, STEP_MS)) goto done;
    result = W2C_SCREEN_MISSING;
    if (!w2c_scnCheckMap(ui->install, game)) goto done;
    result = W2C_SCREEN_CLOSED;
    if (!step(ui, 60, STEP_MS)) goto done;
    /* 623c:0000, and the "Not used" sides 7bab:0194 marks after the
     * scroll's last step: they touch different bytes and nothing between
     * reads them, so the core does both here. */
    w2c_prepareScenarioData(game->scenario_data);
    if (!step(ui, 100, 10 * TICK_MS) || !creating(ui)) goto done;
    w2c_newGameAdopt(game);
    result = W2C_SCREEN_DONE;
done:
    if (result == W2C_SCREEN_MISSING)
        fprintf(stderr, "Cannot read the scenario %s (its .SCN, .MAP or .RD).\n", game->record.scenario);
    for (int y = 0; y < SAVE_H; ++y)
        memcpy(ui->scene + (SAVE_Y + y) * W2_SCREEN_WIDTH + SAVE_X, saved + (size_t)y * SAVE_W, SAVE_W);
    ui->dirty = 1;
    free(saved);
    return result;
}
