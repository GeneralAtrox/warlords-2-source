#include "start_screen.h"
#include "map_picture.h"
#include "menu_bar.h"
#include "w2_music.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* WARLORD2.EXE 1.02a: 7f6f:011e (buttons and menus), 7f77 (the panel),
 * 18ac:000f (event loop), 17c0:0064 (keys). */

enum {
    SCREEN_START = 1,
    NEW_SCENARIO = 100, LOAD_GAME = 101, RANDOM_MAP = 102, BEGIN = 103,
    QUIT_KEY = 17, ALT_LOAD_GAME = 0x126, ALT_LOAD_MAP = 0x12c,
    CMD_SETTINGS = 498, CMD_NEW_GAME = 500, CMD_SAVE_GAME = 501, CMD_LOAD_GAME = 502,
    CMD_SAVE_MAP = 503, CMD_LOAD_MAP = 504, CMD_QUIT = 505,
    STARTUP_GROUP = 66, SCENARIO_PICTURE = 2
};

typedef struct {
    W2cUi *ui;
    W2cMenuBar bar;
    int saved_games, saved_maps;
    W2cScenario scenario;
} Start;

/* The scenario the screen opens on: Erythea, the one 1.02a names at start. */
static int find_scenario(Start *s)
{
    for (int i = 0; w2c_readScenario(s->ui->install, i, &s->scenario); ++i) {
        int same = 1;
        for (const char *a = s->scenario.folder, *b = "Erythea"; same && (*a || *b); ++a, ++b)
            same = toupper((unsigned char)*a) == toupper((unsigned char)*b);
        if (same) return 1;
    }
    return 0;
}

/* 7f77: the dark panel, the scenario's description and its picture. */
static int draw_panel(Start *s)
{
    W2cUi *ui = s->ui;
    snprintf(ui->scenario_folder, sizeof(ui->scenario_folder), "%s", s->scenario.picture);
    w2c_uiFill(ui, 336, 166, 248, 28, 3);
    w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3), 460, 172, s->scenario.description);
    const W2cImage *picture = w2c_uiPicture(ui, SCENARIO_PICTURE);
    if (!picture) return 0;
    w2c_uiBlit(ui, picture, 0, 0, 264, 225, 328, 200);
    return 1;
}

static int draw(Start *s)
{
    W2cUi *ui = s->ui;
    char path[600];
    uint8_t rgb[16][3];
    w2c_installPath(path, sizeof(path), ui->install, "STANDARD.PAL");
    if (!w2c_loadPaletteFile(path, rgb) || !w2c_uiUseScreen(ui, SCREEN_START) || !find_scenario(s)) return 0;
    w2_screenSetPalette(ui->screen, (const uint8_t (*)[3])rgb);
    /* The bar is drawn while every menu is still enabled, so its titles
     * stay black after the menus are turned off below. */
    w2c_menuBuild(&s->bar, ui);
    w2c_menuDrawBar(&s->bar, ui);
    w2c_uiFill(ui, 437, 0, 202, 17, 15);
    if (!w2c_uiDrawQuarters(ui, STARTUP_GROUP, 17) || !draw_panel(s)) return 0;

    s->saved_games = w2c_countSavedGames(ui->install);
    s->saved_maps = w2c_countSavedMaps(ui->install);
    w2c_uiSetLook(ui, NEW_SCENARIO, 1);
    w2c_uiSetLook(ui, BEGIN, 1);
    w2c_uiSetLook(ui, LOAD_GAME, s->saved_games ? 1 : 2);
    w2c_uiSetLook(ui, RANDOM_MAP, 1);
    for (int id = 104; id <= 113; ++id) w2c_uiHide(ui, id);

    w2c_menuEnable(&s->bar, -1, 0);
    w2c_menuEnableCommand(&s->bar, CMD_LOAD_GAME, s->saved_games != 0);
    w2c_menuEnableCommand(&s->bar, CMD_LOAD_MAP, s->saved_maps != 0);
    w2c_menuEnableCommand(&s->bar, CMD_QUIT, 1);
    ui->dirty = 1;
    return 1;
}

/* The handlers of the screens not rebuilt yet; the button comes back up. */
static void stub(Start *s, int button, const char *what)
{
    printf("%.1f ms: %s\n", w2_screenMillis(s->ui->screen), what);
    fflush(stdout);
    if (button) w2c_uiSetLook(s->ui, button, 1);
}

static void act(Start *s, int id)
{
    switch (id) {
    case NEW_SCENARIO: stub(s, id, "New Scenario: would open the scenario chooser (7f77:0725)"); break;
    case LOAD_GAME: stub(s, id, "Load Game: would open the saved game list"); break;
    case RANDOM_MAP: stub(s, id, "Random Map: would switch to random map settings"); break;
    case BEGIN: stub(s, id, "Begin: would create the strategic map and start the game"); break;
    default: break;
    }
}

/* 17c0:0064. Returns 1 when the screen should end. */
static int key(Start *s, int k)
{
    W2cButton *begin = w2c_uiButton(s->ui, BEGIN);
    if (k == QUIT_KEY) return 1;
    if (k >= 'A' && k <= 'Z') return 0;
    if (k == 13 && begin && begin->look == 1) {
        w2c_uiSetLook(s->ui, BEGIN, 0);
        act(s, BEGIN);
    } else if (k == ALT_LOAD_GAME && s->saved_games) stub(s, 0, "Load game: would open the saved game list");
    else if (k == ALT_LOAD_MAP && s->saved_maps) stub(s, 0, "Load map: would open the saved map list");
    else w2c_uiDing(s->ui);
    return 0;
}

static W2cStartResult run(Start *s)
{
    W2cUi *ui = s->ui;
    W2Event e;
    for (;;) {
        W2EventType type = w2c_uiNextEvent(ui, &e);
        int k = 0, x = e.x, y = e.y;
        switch (type) {
        case W2_EVENT_CLOSED: return W2C_START_CLOSED;
        case W2_EVENT_NONE:
            w2c_menuIdle(&s->bar, ui);
            w2c_uiTrackHeld(ui);
            break;
        case W2_EVENT_MOVE: w2c_uiTrackHeld(ui); break;
        case W2_EVENT_LEFT_DOWN:
            if (ui->held >= 0) break;
            if (y < s->bar.height + 2 && x < s->bar.end_x) {
                k = w2c_menuMouse(&s->bar, ui);
                if (k < 0) return W2C_START_CLOSED;
                if (k && key(s, k)) return W2C_START_QUIT;
            } else w2c_uiPress(ui, w2c_uiButtonAt(ui, x, y));
            break;
        case W2_EVENT_LEFT_UP:
            if (ui->held >= 0) act(s, w2c_uiRelease(ui));
            break;
        case W2_EVENT_RIGHT_DOWN:
            if (ui->held < 0) stub(s, 0, "Right button: would show help for what is under the mouse");
            break;
        case W2_EVENT_KEY:
            k = e.key;
            if (w2c_menuKey(&s->bar, ui, &k) < 0) return W2C_START_CLOSED;
            if (key(s, k)) return W2C_START_QUIT;
            break;
        default: break;
        }
    }
}

static W2Music *start_music(W2cUi *ui, W2Song *song)
{
    const char *folder = w2c_string(&ui->files, 7, 0), *name = w2c_string(&ui->files, 8, 0);
    char relative[64], path[600];
    if (!folder || !name) return NULL;
    snprintf(relative, sizeof(relative), "%sR%s", folder, name);
    w2c_installPath(path, sizeof(path), ui->install, relative);
    if (!w2_songLoadXmi(song, path)) return NULL;
    return w2_musicPlay(song, 1);
}

W2cStartResult w2c_runStartScreen(W2cUi *ui, int music)
{
    Start s;
    memset(&s, 0, sizeof(s));
    s.ui = ui;
    if (!draw(&s)) {
        w2c_menuFree(&s.bar);
        return W2C_START_MISSING;
    }
    W2Song song;
    memset(&song, 0, sizeof(song));
    W2Music *player = music ? start_music(ui, &song) : NULL;
    W2cStartResult result = run(&s);
    if (player) w2_musicStop(player);
    w2_songFree(&song);
    w2c_menuFree(&s.bar);
    return result;
}
