#include "start_screen.h"
#include "chooser.h"
#include "setup_screen.h"
#include "start_loop.h"
#include "load_game.h"
#include "map_picture.h"
#include "menu_bar.h"
#include "random_panel.h"
#include "w2_music.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* WARLORD2.EXE 1.02a: 7f6f:0000 (the screen), 0332 and 02bf (the panel),
 * 011e (buttons and menus), 05f5 (Random Map), 18ac:000f (event loop),
 * 17c0:0064 (keys). */

enum {
    SCREEN_START = 1,
    NEW_SCENARIO = 100, LOAD_GAME = 101, RANDOM_MAP = 102, BEGIN = 103,
    FIRST_PANEL_BUTTON = 104, LAST_PANEL_BUTTON = 113,
    QUIT_KEY = 17, ALT_LOAD_GAME = 0x126, ALT_LOAD_MAP = 0x12c,
    CMD_SETTINGS = 498, CMD_NEW_GAME = 500, CMD_SAVE_GAME = 501, CMD_LOAD_GAME = 502,
    CMD_SAVE_MAP = 503, CMD_LOAD_MAP = 504, CMD_QUIT = 505,
    STARTUP_GROUP = 66, SCENARIO_PICTURE = 2, RANDOM_TITLE_GROUP = 0
};

typedef struct {
    W2cUi *ui;
    W2cMenuBar bar;
    int saved_games, saved_maps;
    W2cNewGame *game;
    int result;             /* set by a handler that ends the screen, else -1 */
} Start;

static int same_name(const char *a, const char *b)
{
    for (; *a || *b; ++a, ++b)
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return 0;
    return 1;
}

/* 7f6f:0000, once (DS 2a30): the scenario the screen opens on is Erythea,
 * the one 1.02a names at start, or the first record. */
static int first_scenario(Start *s)
{
    W2cNewGame *game = s->game;
    if (game->record.folder[0]) return 1;
    w2c_randomMapDefaults(&game->random);
    for (int i = 0; w2c_readScenario(s->ui->install, i, &game->record); ++i)
        if (same_name(game->record.folder, "Erythea")) {
            game->scenario = i;
            return 1;
        }
    game->scenario = 0;
    return w2c_readScenario(s->ui->install, 0, &game->record);
}

/* 7f6f:0332: the scenario's picture, or the random map's panel. */
static int w2c_drawStartScreenPanel(Start *s, int part)
{
    W2cUi *ui = s->ui;
    if (s->game->random_map) {
        w2c_randomPanelDraw(ui, &s->game->random, part);
        return 1;
    }
    if (strcmp(ui->scenario_folder, s->game->record.picture)) {
        w2c_freeImage(&ui->pictures[SCENARIO_PICTURE]);
        snprintf(ui->scenario_folder, sizeof(ui->scenario_folder), "%s", s->game->record.picture);
    }
    const W2cImage *picture = w2c_uiPicture(ui, SCENARIO_PICTURE);
    if (!picture) return 0;
    w2c_uiBlit(ui, picture, 0, 0, 264, 225, 328, 200);
    return 1;
}

/* 7f6f:02bf: the dark title box with the description or "A Random World". */
static void w2c_drawStartScreenTitle(Start *s)
{
    W2cUi *ui = s->ui;
    const char *text = s->game->random_map ? w2c_getString(&ui->text, RANDOM_TITLE_GROUP, 0)
                                           : s->game->record.description;
    w2c_uiFill(ui, 336, 166, 248, 28, 3);
    if (text) w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3), 460, 172, text);
}

/* 7f6f:011e: button looks and the menus. */
static void w2c_setStartScreenLooks(Start *s)
{
    W2cUi *ui = s->ui;
    s->saved_games = w2c_countSavedGames(ui->saves);
    s->saved_maps = w2c_countSavedMaps(ui->saves);
    w2c_uiSetLook(ui, NEW_SCENARIO, 1);
    w2c_uiSetLook(ui, BEGIN, 1);
    w2c_uiSetLook(ui, LOAD_GAME, s->saved_games ? 1 : 2);
    w2c_uiSetLook(ui, RANDOM_MAP, s->game->random_map ? 2 : 1);
    if (s->game->random_map) w2c_randomPanelButtons(ui, &s->game->random);
    else w2c_randomPanelHide(ui);

    w2c_menuEnable(&s->bar, -1, 0);
    w2c_menuEnableCommand(&s->bar, CMD_LOAD_GAME, s->saved_games != 0);
    w2c_menuEnableCommand(&s->bar, CMD_LOAD_MAP, s->saved_maps != 0);
    w2c_menuEnableCommand(&s->bar, CMD_QUIT, 1);
    ui->dirty = 1;
}

/* 7f6f:0000(full). full = 1 (first showing, the setup screen's Main Menu)
 * draws the palette and background too; full = 0 (after the chooser) only
 * the panel, title, buttons and menus. The bar is never redrawn here: it
 * keeps what the program's start (or the setup screen) drew. */
static int draw(Start *s, int full)
{
    W2cUi *ui = s->ui;
    if (!first_scenario(s)) return 0;
    if (!strcmp(s->game->record.scenario, "random")) s->game->random_map = 1;
    if (full) {
        char path[600];
        uint8_t rgb[16][3];
        w2c_installPath(path, sizeof(path), ui->install, "STANDARD.PAL");
        if (!w2c_loadPaletteFile(path, rgb)) return 0;
        w2_screenSetPalette(ui->screen, (const uint8_t (*)[3])rgb);
    }
    w2c_uiFill(ui, 437, 0, 202, 17, 15);    /* 8cd0:0998 */
    if (!w2c_uiUseScreen(ui, SCREEN_START)) return 0;
    if (full && !w2c_uiDrawQuarters(ui, STARTUP_GROUP, 17)) return 0;
    if (!w2c_drawStartScreenPanel(s, W2C_PANEL_ALL)) return 0;
    w2c_drawStartScreenTitle(s);
    w2c_setStartScreenLooks(s);
    return 1;
}

/* The handlers of the screens not rebuilt yet; the button comes back up. */
static void stub(Start *s, int button, const char *what)
{
    printf("%.1f ms: %s\n", w2_screenMillis(s->ui->screen), what);
    fflush(stdout);
    if (button) w2c_uiSetLook(s->ui, button, 1);
}

/* What a new-game screen's ending means here. The chooser's OK and Cancel
 * end in 7f6f:0000(0) (full 0); Main Menu in 7f6f:0000(1) (1.02a
 * 7ba0:0ee0). full -1: nothing is redrawn. */
static void finish(Start *s, W2cScreenResult r, int full)
{
    switch (r) {
    case W2C_SCREEN_START_GAME: s->result = W2C_START_GAME; break;
    case W2C_SCREEN_QUIT: s->result = W2C_START_QUIT; break;
    case W2C_SCREEN_CLOSED: s->result = W2C_START_CLOSED; break;
    case W2C_SCREEN_MISSING: s->result = W2C_START_MISSING; break;
    case W2C_SCREEN_MAIN_MENU: full = 1; /* fall through */
    default:
        if (full >= 0 && !draw(s, full)) s->result = W2C_START_MISSING;
        break;
    }
}

static void act(Start *s, int id, int x)
{
    switch (id) {
    case NEW_SCENARIO:                      /* 058d: the button stays pressed under the dialog */
        finish(s, w2c_runChooser(s->ui, &s->bar, s->game), 0);
        break;
    case LOAD_GAME:                         /* 7721:026b over the pressed button */
        finish(s, w2c_runLoadGame(s->ui, &s->bar, s->game), 0);
        break;
    case RANDOM_MAP:                        /* 05f5 */
        s->game->random_map = 1;
        w2c_drawStartScreenPanel(s, W2C_PANEL_ALL);
        w2c_drawStartScreenTitle(s);
        w2c_setStartScreenLooks(s);
        break;
    case BEGIN:                             /* 060f */
        w2c_uiSetLook(s->ui, id, 1);
        finish(s, w2c_runNewGameSetup(s->ui, &s->bar, s->game), -1);
        break;
    default:
        if (id >= FIRST_PANEL_BUTTON && id <= LAST_PANEL_BUTTON) {
            int part = w2c_randomPanelAct(s->ui, &s->game->random, id, x);
            if (part > -2) w2c_drawStartScreenPanel(s, part);
            w2c_setStartScreenLooks(s);
        }
        break;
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
        act(s, BEGIN, 0);
    } else if (k == ALT_LOAD_GAME && s->saved_games) finish(s, w2c_runLoadGame(s->ui, &s->bar, s->game), 0);
    else if (k == ALT_LOAD_MAP && s->saved_maps) stub(s, 0, "Load map: would open the saved map list");
    else w2c_uiDing(s->ui);
    return 0;
}

static W2cStartResult run(Start *s)
{
    W2cUi *ui = s->ui;
    W2Event e;
    for (;;) {
        if (s->result >= 0) return (W2cStartResult)s->result;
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
            if (ui->held >= 0) act(s, w2c_uiRelease(ui), x);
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
    const char *folder = w2c_getFileString(&ui->text, 7, 0), *name = w2c_getFileString(&ui->text, 8, 0);
    char relative[64], path[600];
    if (!folder || !name) return NULL;
    snprintf(relative, sizeof(relative), "%sR%s", folder, name);
    w2c_installPath(path, sizeof(path), ui->install, relative);
    if (!w2_songLoadXmi(song, path)) return NULL;
    return w2_musicPlay(song, 1);
}

W2cStartResult w2c_runStartScreen(W2cUi *ui, W2cNewGame *game, int music)
{
    Start s;
    memset(&s, 0, sizeof(s));
    s.ui = ui;
    s.game = game;
    s.result = -1;
    /* The program's start draws the bar while every menu is still enabled,
     * so its titles stay black after 7f6f:011e turns the menus off. */
    w2c_menuBuild(&s.bar, ui);
    w2c_menuDrawBar(&s.bar, ui);
    if (!w2c_startLoop(ui, game, &s.bar) || !draw(&s, 1)) {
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
