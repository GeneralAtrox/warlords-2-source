#include "game_screen.h"
#include "dialog_kit.h"
#include "game_draw.h"
#include "game_orders.h"
#include "game_save.h"
#include "game_world.h"
#include "sound_device.h"
#include "text_lookup.h"
#include "ui_data.h"
#include <stdio.h>
#include <string.h>

/* WARLORD2.EXE 1.02: 8065:0000 (game_screen_start), 7bab:0cfe's tail,
 * 17be:0064's game keys (Quit 7721:0000, New Game 7721:019d, About
 * 7721:0084), 8065:1160 (no human side). */

enum {
    GAME_BUTTONS = 0, FRAME_GROUP = 0x41, TERRAIN = 0, HERO_LEVEL_HUMAN = 0,
    QUIT_KEY = 17, ABOUT_KEY = '?', NEW_GAME_KEY = 0x131, SAVE_GAME_KEY = 0x11f, SAVE_GROUP = 0x2e,
    QUIT_GROUP = 0x2c, NEW_GAME_GROUP = 0x2d, ABOUT_GROUP = 0x8b, NO_HUMANS_GROUP = 0xe
};

static W2cGameScreen screen;
static W2cGameScreen *live;

static void human_turn(W2cGameScreen *s)
{
    const W2cGame *g = &w2c_game;
    int side = g->rules.current_side;
    w2c_gameDrawTactical(s);
    w2c_gameDrawStrategic(s);
    w2c_gameButtonsAndMenus(s);
    printf("turn %d: %.20s (side %d) to play, view at %d,%d\n", w2c_gameTurn(&g->turn),
           (const char *)g->scenario + side * 0x14, side, g->new_world.viewport.x, g->new_world.viewport.y);
    fflush(stdout);
}

static int16_t service(W2cTurn *t, W2cTurnEvent event, int16_t arg)
{
    (void)t;
    switch (event) {
    case W2C_ROLL_DIPLOMACY: return w2c_gameRoll(NULL, arg, 0);
    case W2C_ROLL_SIDE: return w2c_gameRoll(NULL, arg, -1);
    case W2C_ROLL_RECRUIT_OFFSET: return w2c_gameRoll(NULL, arg, -2);
    case W2C_DRAW_TURN_STRIP:
        if (live) w2c_gameDrawTurnStrip(live, 0, 0);
        return 0;
    case W2C_HUMAN_TURN:
        if (live) human_turn(live);
        return 0;
    case W2C_END_TURN_DISPLAY:          /* 8065:2074: 8065:0418 */
        w2c_gameSideReport(w2c_game.rules.current_side);
        if (live) w2c_gameButtonsGrey(live);
        return 0;
    case W2C_END_TURN_REDRAW:           /* 8065:2074: 8611:006c and 8065:0aeb */
        if (live) {
            w2c_gameDrawTactical(live);
            w2c_gameDrawArmyPanel(live);
        }
        return 0;
    case W2C_END_COMPUTER_DISPLAY:
        w2c_gameSideReport(w2c_game.rules.current_side);
        return 0;
    default: return 0;
    }
}

static void notify(W2cSelection *selection, W2cOrderEvent event)
{
    (void)selection;
    (void)event;
}

/* A second game starts from an empty world in the same blocks. */
static int empty_world(void)
{
    W2cGame *g = &w2c_game;
    if (!g->tiles) return w2c_gameAllocate();
    uint16_t *tiles = g->tiles;
    uint8_t *overlay = g->overlay, *terrain = g->terrain, *explored = g->new_world.explored;
    W2cSelectedArmy *armies = g->armies;
    int16_t *weights = g->weights;
    memset(g, 0, sizeof(*g));
    memset(tiles, 0, W2C_GAME_CELLS * sizeof(*tiles));
    memset(overlay, 0, W2C_GAME_CELLS);
    memset(terrain, 0, W2C_GAME_CELLS * sizeof(*terrain));
    memset(explored, 0, W2C_GAME_CELLS);
    memset(armies, 0, 1000 * sizeof(*armies));
    memset(weights, 0, W2C_GAME_CELLS * sizeof(*weights));
    g->tiles = tiles;
    g->overlay = overlay;
    g->terrain = terrain;
    g->new_world.explored = explored;
    g->armies = armies;
    g->weights = weights;
    return 1;
}

/* The scenario segment Begin prepared (or the save), its map words, road
 * overlay and items, connected as a new game or a saved one. */
static int read_world(W2cGameScreen *s)
{
    W2cGame *g = &w2c_game;
    W2cNewGame *game = s->game;
    char army[600], prefix[600];
    if (!empty_world()) return 0;
    g->service = service;
    g->notify = notify;
    g->random_state = game->random_state;
    snprintf(army, sizeof(army), "%s/TERRAIN%d/ARMYTYPE.DAT", s->ui->install, TERRAIN);
    if (!w2c_gameReadFile(army, g->types, sizeof(g->types))) return 0;
    if (game->from_save)
        return w2c_gameReadSave(game->save_path) && w2c_gameConnect(W2C_CLASSIC_102A, 1, 1, army);
    memcpy(g->scenario, game->scenario_data, sizeof(g->scenario));
    snprintf(prefix, sizeof(prefix), "%s/%s/%s", s->ui->install, game->record.folder, game->record.folder);
    return w2c_gameReadScenarioFile(prefix, ".MAP", g->tiles, W2C_GAME_CELLS * sizeof(*g->tiles)) &&
           w2c_gameReadScenarioFile(prefix, ".RD", g->overlay, W2C_GAME_CELLS) && w2c_gameReadItems(prefix) &&
           w2c_gameConnect(W2C_CLASSIC_102A, 0, 1, army);
}

/* 8065:0174, 0519 and 545c:00aa, then 2372:132f(0): every title black. */
static void looks_and_bar(W2cGameScreen *s)
{
    w2c_gameButtonsAndMenus(s);
    w2c_menuDrawBar(&s->bar, s->ui);
    w2c_gameDrawTurnStrip(s, 1, 1);     /* the bar's white runs under the strip */
}

static int ask(W2cGameScreen *s, int group, int lines_from)
{
    W2cText *text = &s->ui->text;
    const char *lines[4] = {NULL, NULL, NULL, NULL};
    for (int i = 0; i < 4; ++i) lines[i] = w2c_getString(text, (int16_t)group, (int16_t)(lines_from + i));
    int answer = w2c_messageBox(s->ui, &s->bar, w2c_getString(text, (int16_t)group, 0), lines);
    if (answer != W2C_ANSWER_CLOSED && w2c_uiUseScreen(s->ui, GAME_BUTTONS)) looks_and_bar(s);
    return answer;
}

/* 7721:0084: "Warlords II", the version and, in DOS, three memory figures
 * Windows has no counterpart for. */
static int about(W2cGameScreen *s)
{
    W2cText *text = &s->ui->text;
    const char *lines[4] = {"", "Version 1.02a", "", NULL};
    int answer = w2c_messageBox(s->ui, &s->bar, w2c_getString(text, ABOUT_GROUP, 0), lines);
    if (answer != W2C_ANSWER_CLOSED && w2c_uiUseScreen(s->ui, GAME_BUTTONS)) looks_and_bar(s);
    return answer;
}

/* The slot Save game opens on (7721:093b's `last`). */
static int last_save;

/* Save game (Alt+S): 7721:093b lists the ten slots, then 7721:0a46 writes the game (game_save.h). 7721:0995's
 * name prompt is not drawn natively yet: a used slot keeps its name, an empty one takes the scenario's. */
static int save_game(W2cGameScreen *s)
{
    W2cUi *ui = s->ui;
    W2cSlots slots;
    char names[W2C_SLOTS][W2C_PICK_NAME];
    w2c_readSavedGameNames(ui->saves, &slots);
    for (int i = 0; i < W2C_SLOTS; ++i) snprintf(names[i], W2C_PICK_NAME, "%s", slots.used[i] ? slots.names[i] : "");
    int slot = w2c_listPicker(ui, &s->bar, w2c_getString(&ui->text, SAVE_GROUP, 0), names, W2C_SLOTS, last_save);
    if (slot == W2C_PICK_CLOSED) return W2C_GAME_CLOSED;
    if (slot >= 0) {
        const char *name = slots.used[slot] && slots.names[slot][0] ? slots.names[slot] : s->game->record.name;
        const W2cDataFiles *files = w2c_programFiles(ui->install, ui->saves, &ui->text);
        int ok = w2c_saveRunningGame(files, slot, name, &s->game->record);
        printf("save game %d \"%.14s\" %s\n", slot, name, ok ? "written" : "failed");
        last_save = slot;
    }
    if (w2c_uiUseScreen(ui, GAME_BUTTONS)) {
        w2c_gameDrawTactical(s);
        w2c_gameDrawStrategic(s);
        w2c_gameDrawArmyPanel(s);
        w2c_gameDrawInfoPanel(s);
        looks_and_bar(s);
    }
    return -1;
}

static int item_key(int k)
{
    for (int m = 0; m < W2C_MENUS; ++m)
        for (int i = 0; i < w2c_menus[m].count; ++i)
            if (w2c_menus[m].items[i].key == k && w2c_menus[m].items[i].text[0] != '%') return 1;
    return 0;
}

/* 17be:0064 on the game screen. Returns a result, or -1 to go on. */
static int key(W2cGameScreen *s, int k)
{
    int answer;
    switch (k) {
    case QUIT_KEY:
        answer = ask(s, QUIT_GROUP, 1);
        return answer == W2C_ANSWER_YES ? W2C_GAME_QUIT : answer == W2C_ANSWER_CLOSED ? W2C_GAME_CLOSED : -1;
    case NEW_GAME_KEY:
        answer = ask(s, NEW_GAME_GROUP, 1);
        return answer == W2C_ANSWER_YES ? W2C_GAME_NEW : answer == W2C_ANSWER_CLOSED ? W2C_GAME_CLOSED : -1;
    case ABOUT_KEY: return about(s) == W2C_ANSWER_CLOSED ? W2C_GAME_CLOSED : -1;
    case SAVE_GAME_KEY: return save_game(s);
    default: break;
    }
    if (k >= 'A' && k <= 'Z') return -1;
    if (w2c_gameOrderKey(s, k)) return -1;
    if (item_key(k)) printf("%.1f ms: key %d's command is not rebuilt yet\n", w2_screenMillis(s->ui->screen), k);
    else w2c_uiDing(s->ui);
    return -1;
}

static W2cGameResult run(W2cGameScreen *s)
{
    W2cUi *ui = s->ui;
    W2Event e;
    for (;;) {
        W2EventType type = w2c_uiNextEvent(ui, &e);
        int k = 0, id;
        switch (type) {
        case W2_EVENT_CLOSED: return W2C_GAME_CLOSED;
        case W2_EVENT_NONE:
            w2c_menuIdle(&s->bar, ui);
            w2c_uiTrackHeld(ui);
            break;
        case W2_EVENT_MOVE: w2c_uiTrackHeld(ui); break;
        case W2_EVENT_LEFT_DOWN:
            if (ui->held >= 0) break;
            if (e.y < s->bar.height + 2 && e.x < s->bar.end_x) {
                k = w2c_menuMouse(&s->bar, ui);
                if (k < 0) return W2C_GAME_CLOSED;
            } else if ((id = w2c_uiButtonAt(ui, e.x, e.y)) >= 0 || !w2c_gameMapClick(s, e.x, e.y))
                w2c_uiPress(ui, id);
            break;
        case W2_EVENT_LEFT_UP:
            if (ui->held < 0 || (id = w2c_uiRelease(ui)) < 0) break;
            if (w2c_gameOrderButton(s, id)) break;
            printf("%.1f ms: button %d is not rebuilt yet\n", w2_screenMillis(ui->screen), id);
            w2c_uiSetLook(ui, id, 1);
            break;
        case W2_EVENT_KEY:
            k = e.key;
            if (w2c_menuKey(&s->bar, ui, &k) < 0) return W2C_GAME_CLOSED;
            break;
        default: break;
        }
        if (k) {
            int r = key(s, k);
            if (r >= 0) return (W2cGameResult)r;
        }
    }
}

/* 8065:0000(0, new) with 7bab:0cfe's 0aeb and 0a6e before it; a loaded
 * game first gets the game screen's frame (the setup screen's, group 0x41). */
static int start(W2cGameScreen *s)
{
    W2cUi *ui = s->ui;
    W2cGame *g = &w2c_game;
    int fresh = !s->game->from_save;
    w2_screenSetPalette(ui->screen, (const uint8_t (*)[3])s->graphics.palette.colors);
    if (!fresh && !w2c_uiDrawQuarters(ui, FRAME_GROUP, 17)) return 0;
    if (fresh) {
        w2c_gameDrawArmyPanel(s);
        if (g->rules.hidden_map) w2c_gameBlankMaps(s);
    }
    w2c_gameDrawTurnStrip(s, 1, 1);
    if (!w2c_uiUseScreen(ui, GAME_BUTTONS)) return 0;
    if (!fresh) {
        w2c_gameDrawTactical(s);
        w2c_gameDrawStrategic(s);
    }
    w2c_gameDrawArmyPanel(s);
    w2c_gameDrawInfoPanel(s);
    looks_and_bar(s);
    if (!fresh) return 1;
    w2c_gameButtonsGrey(s);
    if (!g->rules.hidden_map) w2c_gameDrawStrategic(s);
    int humans = 0;
    for (int i = 0; i < 8; ++i) humans += g->turn.active[i] && g->turn.levels[i] == HERO_LEVEL_HUMAN;
    if (!humans) {  /* 8065:1160 */
        const char *lines[4] = {w2c_getString(&ui->text, NO_HUMANS_GROUP, 1), NULL, NULL, NULL};
        if (w2c_messageBox(ui, &s->bar, w2c_getString(&ui->text, NO_HUMANS_GROUP, 0), lines) == W2C_ANSWER_CLOSED)
            return 0;
        if (!w2c_uiUseScreen(ui, GAME_BUTTONS)) return 0;
    }
    w2c_turnLoop(&g->turn);
    return 1;
}

W2cGameResult w2c_runGame(W2cUi *ui, W2cNewGame *game)
{
    W2cGameScreen *s = &screen;
    W2cGameResult result = W2C_GAME_MISSING;
    memset(s, 0, sizeof(*s));
    s->ui = ui;
    s->game = game;
    if (!read_world(s)) {
        fprintf(stderr, "Cannot read or connect %s's world.\n", game->record.name);
        return W2C_GAME_MISSING;
    }
    W2cGame *g = &w2c_game;
    ui->text.random = &g->random_state;
    if (!w2c_loadBoardGraphics(&s->graphics, ui->install, TERRAIN, W2C_CLASSIC_102A) ||
        !w2c_loadMapColors(&s->colors, ui->install, TERRAIN)) {
        fprintf(stderr, "Cannot read the map pictures or colours in %s.\n", ui->install);
        ui->text.random = &game->random_state;
        return W2C_GAME_MISSING;
    }
    w2c_buildStrategicMap(&s->colors, (int16_t)g->scenario[0x161], g->tiles, g->overlay, s->strategic);
    w2c_menuBuild(&s->bar, ui);
    live = s;
    printf("game screen: %s, %s game, %d cities, %d armies\n", game->record.name, game->from_save ? "saved" : "new",
           g->rules.city_count, g->world.army_count);
    if (start(s)) result = run(s);
    live = NULL;
    game->random_state = g->random_state;
    ui->text.random = &game->random_state;
    w2c_menuFree(&s->bar);
    w2c_freeBoardGraphics(&s->graphics);
    return result;
}
