#include "setup_screen.h"
#include "creating_map.h"
#include "game_dialogs.h"
#include "map_picture.h"
#include "random_map.h"
#include "scenario_load.h"
#include "setup_draw.h"
#include <stdio.h>
#include <string.h>

/* WARLORD2.EXE 1.02a 7ba0:0000 (auto_ui_options_menu) and the setup
 * screen's handlers (dispatched by 17c0:04d8, keys by 17c0:0064). */

enum {
    CYCLE = 125, SETUP_SIDE = 133, BEGIN = 141, MAIN_MENU = 142, GREATEST_ON = 143, GREATEST_OFF = 144,
    PRESET = 145, EDIT_OPTIONS = 148, CHARACTER = 149, RECALL = 157, RANDOM_CHARACTERS = 158,
    QUIT_KEY = 17, ALT_LOAD_GAME = 0x126, ALT_LOAD_MAP = 0x12c, SCREEN_GROUP = 0x41
};

typedef struct {
    W2cUi *ui;
    W2cMenuBar *bar;
    W2cNewGame *game;
    int result;     /* a W2cScreenResult once a handler ends the screen, else -1 */
} Setup;

static void say(W2cUi *ui, const char *what)
{
    printf("%.1f ms: %s\n", w2_screenMillis(ui->screen), what);
    fflush(stdout);
}

/* 7ba0:0000 with arguments (0, 0, 0, 1), as a dialog's close calls it:
 * the screen's buttons again and their looks. */
static void buttons_back(Setup *s)
{
    w2c_uiUseScreen(s->ui, W2C_SCREEN_SETUP);
    w2c_setupLooks(s->ui, s->bar, s->game);
}

/* 7ba0:0d03 start_game_from_setup. */
static void begin(Setup *s)
{
    W2cNewGame *g = s->game;
    int playing = 0;
    for (int i = 0; i < W2C_SIDES; ++i) playing += g->sides[i].in_play && g->sides[i].level != W2C_NOT_PLAYING;
    if (playing < 1) {
        w2c_uiDing(s->ui);
        w2c_setupLooks(s->ui, s->bar, g);
        return;
    }
    if (!w2c_writeOptions(s->ui->install, s->ui->edition, g->options)) say(s->ui, "Begin: cannot write DATA\\OPTIONS.DAT");
    for (int i = 0; i < W2C_SIDES; ++i) {
        W2cSideChoice *side = &g->sides[i];
        if (!side->in_play) {
            side->controller = W2C_COMPUTER;
            side->level = W2C_KNIGHT;
        }
        if (side->level == W2C_NOT_PLAYING) {
            side->in_play = 0;
            side->controller = W2C_COMPUTER;
            side->level = W2C_KNIGHT;
            int city = w2c_scnCityAt(g, w2c_scnWord(g, W2C_SCN_CAPITALS + i * 0x14),
                                     w2c_scnWord(g, W2C_SCN_CAPITALS + 2 + i * 0x14));
            if (city >= 0) g->scenario_data[city * 0x41 + 0x1592] = 0xf;
        }
        if (side->controller == W2C_HUMAN) side->level = W2C_WARLORD;
    }
    w2c_newGameEncodeSides(g);
    say(s->ui, "Begin: music_cue(0xb) and advisor_speak(1) are not rebuilt");
    /* The options into 3c04 in opt_* order (7ba0:0e39). */
    static const int at[W2C_GAME_OPTIONS] = {0x11a, 0x11c, 0x11e, 0x124, 0x12a, 0x132, 0x126, 0x128, 0x12c, 0x122};
    for (int i = 0; i < W2C_GAME_OPTIONS; ++i) w2c_scnSetWord(g, at[i], g->options[i]);
    if (s->ui->edition == W2C_CLASSIC_111) w2c_scnSetWord(g, 0x114, g->options[W2C_OPT_RAZING]);
    w2c_scnSetWord(g, W2C_SCN_ALL_COMPUTER, g->all_computer);
    w2c_scnSetWord(g, W2C_SCN_STARTED, 0);
    s->result = W2C_SCREEN_START_GAME;
}

/* 7ba0:0a53: the side's player goes human, Knight, Lord, Warlord, not
 * playing, human; the old look rolls down three frames, a tick apart. */
static void w2c_cycleSetupSideDifficulty(Setup *s, int i)
{
    W2cSideChoice *side = &s->game->sides[i];
    if (!side->in_play) {
        w2c_setupLooks(s->ui, s->bar, s->game);
        return;
    }
    int old = side->controller == W2C_HUMAN ? 4 : side->level;
    if (side->controller == W2C_HUMAN) {
        side->controller = W2C_COMPUTER;
        side->level = W2C_KNIGHT;
    } else if (side->level == W2C_WARLORD) side->level = W2C_NOT_PLAYING;
    else if (side->level == W2C_NOT_PLAYING) {
        side->level = W2C_KNIGHT;
        side->controller = W2C_HUMAN;
    } else ++side->level;
    side->leader = 0;
    static const int src_x[5] = {120, 200, 280, 360, 40};
    static const int at_x[2] = {96, 280};
    for (int frame = 1; frame < 4; ++frame) {
        w2c_setupPicture(s->ui, W2C_PIC_SETUPBU, src_x[old], frame * 25, 80, 25, at_x[i / 4], 52 + (i % 4) * 90);
        if (!w2c_uiWait(s->ui, 54.925)) {
            s->result = W2C_SCREEN_CLOSED;
            return;
        }
    }
    w2c_setupSide(s->ui, s->game, i, 0);
    w2c_setupRating(s->ui, s->game);
    w2c_setupLooks(s->ui, s->bar, s->game);
}

/* 7ba0:0eed: "I am the Greatest" makes every side a computer Warlord. */
static void w2c_toggleGreatestChallenge(Setup *s, int on)
{
    if (on)
        for (int i = 0; i < W2C_SIDES; ++i) {
            W2cSideChoice *side = &s->game->sides[i];
            if (!side->in_play) continue;
            side->controller = W2C_COMPUTER;
            if (side->level != W2C_WARLORD) side->leader = 0;
            side->level = W2C_WARLORD;
        }
    s->game->all_computer = on;
    w2c_setupSide(s->ui, s->game, -1, 0);
    w2c_setupRating(s->ui, s->game);
    w2c_setupLooks(s->ui, s->bar, s->game);
}

/* 7ba0:2056: each playing computer side a random leader card. */
static void w2c_assignRandomCharacters(Setup *s)
{
    for (int i = 0; i < W2C_SIDES; ++i) {
        W2cSideChoice *side = &s->game->sides[i];
        if (!side->in_play || side->controller != W2C_COMPUTER || side->level == W2C_NOT_PLAYING) continue;
        int cards = w2c_leaderCards(s->ui->install, side->level);
        side->leader = w2c_dice(&s->game->random_state, 1, (int16_t)(cards - 1), 0);
        w2c_setupSide(s->ui, s->game, i, 0);
    }
    w2c_setupLooks(s->ui, s->bar, s->game);
}

static void dialog_ended(Setup *s, W2cScreenResult r)
{
    if (r == W2C_SCREEN_QUIT || r == W2C_SCREEN_CLOSED || r == W2C_SCREEN_MISSING) s->result = r;
}

static void act(Setup *s, int id)
{
    W2cNewGame *g = s->game;
    if (id >= CYCLE && id < CYCLE + 8) w2c_cycleSetupSideDifficulty(s, id - CYCLE);
    else if ((id >= SETUP_SIDE && id < SETUP_SIDE + 8) || (id >= CHARACTER && id < CHARACTER + 8)) {
        /* 7ba0:16ef; after the dialog 1fdc / 2029: 7ba0:0000(0,0,0,1), 0639(side, 1). */
        int side = id >= CHARACTER ? id - CHARACTER : id - SETUP_SIDE;
        if (!g->sides[side].in_play) {
            w2c_setupLooks(s->ui, s->bar, g);
            return;
        }
        W2cScreenResult r = w2c_runSetupSide(s->ui, s->bar, g, side);
        dialog_ended(s, r);
        if (s->result >= 0) return;
        buttons_back(s);
        if (r == W2C_SCREEN_DONE) w2c_setupSide(s->ui, g, side, 1);  /* OK only: 1fdc skips it */
    } else if (id == BEGIN) begin(s);
    else if (id == MAIN_MENU) s->result = W2C_SCREEN_MAIN_MENU;
    else if (id == GREATEST_ON || id == GREATEST_OFF) w2c_toggleGreatestChallenge(s, id == GREATEST_ON);
    else if (id >= PRESET && id < PRESET + 3) {
        w2c_applySetupPreset(g, id - PRESET, s->ui->edition);
        w2c_setupRating(s->ui, g);
        w2c_setupLooks(s->ui, s->bar, g);
    } else if (id == EDIT_OPTIONS) {
        /* 7ba0:12a7; Done (16cb): 7ba0:0000(0,0,0,1), then the rating. */
        dialog_ended(s, w2c_runGameOptions(s->ui, s->bar, g));
        if (s->result >= 0) return;
        buttons_back(s);
        w2c_setupRating(s->ui, g);
    } else if (id == RECALL) {
        w2c_readOptions(s->ui->install, s->ui->edition, g->options);
        w2c_setupRating(s->ui, g);
        w2c_setupLooks(s->ui, s->bar, g);
    } else if (id == RANDOM_CHARACTERS) w2c_assignRandomCharacters(s);
}

/* 17c0:0064 on this screen: Enter is Begin, Esc is Main Menu. */
static void key(Setup *s, int k)
{
    int saved_games = w2c_countSavedGames(s->ui->saves), saved_maps = w2c_countSavedMaps(s->ui->saves);
    int target = k == 13 ? BEGIN : k == 27 ? MAIN_MENU : 0;
    int button = target + w2c_setupButtonShift(s->ui);
    W2cButton *b = target ? w2c_uiButton(s->ui, button) : NULL;
    if (k == QUIT_KEY) s->result = W2C_SCREEN_QUIT;
    else if (k >= 'A' && k <= 'Z') return;
    else if (b && b->active && b->look == 1) {
        w2c_uiSetLook(s->ui, button, 0);
        act(s, target);
    } else if (k == ALT_LOAD_GAME && saved_games) say(s->ui, "Load game: would open the saved game list");
    else if (k == ALT_LOAD_MAP && saved_maps) say(s->ui, "Load map: would open the saved map list");
    else w2c_uiDing(s->ui);
}

static W2cScreenResult run(Setup *s)
{
    W2cUi *ui = s->ui;
    W2Event e;
    for (;;) {
        if (s->result >= 0) return (W2cScreenResult)s->result;
        W2EventType type = w2c_uiNextEvent(ui, &e);
        int k = 0;
        switch (type) {
        case W2_EVENT_CLOSED: return W2C_SCREEN_CLOSED;
        case W2_EVENT_NONE:
            w2c_menuIdle(s->bar, ui);
            w2c_uiTrackHeld(ui);
            break;
        case W2_EVENT_MOVE: w2c_uiTrackHeld(ui); break;
        case W2_EVENT_LEFT_DOWN:
            if (ui->held >= 0) break;
            if (e.y < s->bar->height + 2 && e.x < s->bar->end_x) {
                k = w2c_menuMouse(s->bar, ui);
                if (k < 0) return W2C_SCREEN_CLOSED;
                if (k) key(s, k);
            } else w2c_uiPress(ui, w2c_uiButtonAt(ui, e.x, e.y));
            break;
        case W2_EVENT_LEFT_UP:
            if (ui->held >= 0) act(s, w2c_uiRelease(ui) - w2c_setupButtonShift(ui));
            break;
        case W2_EVENT_RIGHT_DOWN:
            if (ui->held < 0) say(ui, "Right button: would show help for what is under the mouse");
            break;
        case W2_EVENT_KEY:
            k = e.key;
            if (w2c_menuKey(s->bar, ui, &k) < 0) return W2C_SCREEN_CLOSED;
            key(s, k);
            break;
        default: break;
        }
    }
}

/* 7ba0:0000 for (0, 1, ...): the setup screen drawn over SCREEN0-3. */
static void draw_setup(Setup *s)
{
    W2cUi *ui = s->ui;
    w2c_readOptions(ui->install, ui->edition, s->game->options);
    w2c_setupMarble(ui);
    w2c_setupSide(ui, s->game, -1, 0);
    w2c_setupRating(ui, s->game);
    w2c_setupLogo(ui);
    w2c_setupQuote(ui, s->game);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    const char *options = w2c_string(&ui->strings, 7, 0), *game = w2c_string(&ui->strings, 7, 1);
    if (options) w2c_uiTextCentred(ui, font, 512, 48, options);
    if (game) w2c_uiTextCentred(ui, font, 512, 206, game);
    buttons_back(s);
}

/* 7bab:10e8 random_map_setup (w2c_launchRandomMapFromSetup): six random letters name the world, each "(?)"
 * slider takes a die (0 to 6), then the generator (random_map.h) writes RANDOM\RANDOM.*, which Begin loads like
 * any scenario. Its scroll (STRING.DAT group 0x88) and the map preview are not drawn yet. */
static int make_random_world(W2cUi *ui, W2cNewGame *game)
{
    char title[7] = {0};
    int16_t sliders[4];
    for (int i = 0; i < 6; ++i) title[i] = (char)(w2c_dice(&game->random_state, 1, 90, 0) + ' ');
    for (int i = 0; i < 4; ++i)
        sliders[i] = game->random.chosen[i] ? (int16_t)game->random.value[i] : w2c_dice(&game->random_state, 1, 7, -1);
    W2cRandomMapHost host;
    memset(&host, 0, sizeof(host));
    host.install = ui->install;
    host.terrain = game->random.terrain;
    host.allies = game->random.allies;
    if (!w2c_generateRandomMapFiles(&host, &game->random_state, sliders)) return 0;
    snprintf(game->record.name, sizeof(game->record.name), "%s", title);
    snprintf(game->record.folder, sizeof(game->record.folder), "RANDOM");
    snprintf(game->record.scenario, sizeof(game->record.scenario), "RANDOM");
    printf("random world \"%s\": water %d, hills %d, cities %d, forest %d\n", title, sliders[0], sliders[1],
           sliders[2], sliders[3]);
    return 1;
}

W2cScreenResult w2c_runNewGameSetup(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game)
{
    Setup s = {ui, bar, game, -1};
    if (game->random_map && !make_random_world(ui, game)) {
        say(ui, "Cannot make a random world from RANDOM\\RANDOM.DAT and its template scenario");
        return W2C_SCREEN_MISSING;
    }
    /* 7ba0:0000(1, 1, 1, 0) as the start screen's Begin calls it. */
    if (!w2c_uiDrawQuarters(ui, SCREEN_GROUP, 17)) return W2C_SCREEN_MISSING;
    w2c_menuDrawBar(bar, ui);   /* 234a:1204(0): titles black or grey as their menus are on */
    /* 7ba0:0000 hides the mouse (229d:0792) until the setup screen is up. */
    uint8_t *cursor = ui->cursors.pixels;
    ui->cursors.pixels = NULL;
    W2cScreenResult r = w2c_runCreatingMap(ui, game);
    ui->cursors.pixels = cursor;
    ui->dirty = 1;
    if (r != W2C_SCREEN_DONE) return r;
    w2c_scnSetWord(game, W2C_SCN_RANDOM_MAP, game->random_map);
    char path[600];
    uint8_t rgb[16][3];
    w2c_installPath(path, sizeof(path), ui->install, "STANDARD.PAL");
    if (w2c_loadPaletteFile(path, rgb)) w2_screenSetPalette(ui->screen, (const uint8_t (*)[3])rgb);
    if (w2c_scnWord(game, W2C_SCN_TUTORIAL)) {
        memcpy(game->options, w2c_optionPresets[0], sizeof(w2c_optionPresets[0]));
        say(ui, "Tutorial: would show TUTORIA\\TWARLORD.GFX (8065:168d), not rebuilt");
        begin(&s);
        return s.result >= 0 ? (W2cScreenResult)s.result : W2C_SCREEN_MAIN_MENU;
    }
    draw_setup(&s);
    return run(&s);
}
