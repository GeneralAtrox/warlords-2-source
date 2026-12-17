/* WAR2: the Windows program for Warlords II Classic. Like the original
 * WAR2.BAT it plays the opening unless a saved game is named on the command
 * line, then shows the start screen, and from Begin or a loaded game the game
 * screen up to the first human turn. A SAVE named on the command line (a
 * SAVE\SAVEn.DAT file) goes straight to the game screen.
 *
 *   WAR2 [INSTALL] [SAVE] [--headless] [--no-opening] [--shots DIR]
 *        [--key MS] [--input SCRIPT] [--seed N] [--quote N] [--dialog SPEC] [--saves DIR]
 *   WAR2 [INSTALL] --ai-only [--headless] [--ai-turns N] [--seed N]
 *
 * INSTALL is the Classic installation folder; without it the program uses
 * W2_CLASSIC_INSTALL, then its own folder. --headless runs on a virtual clock
 * with no window and ends half a second after the last scripted step,
 * --shots saves a BMP at the end of each opening stage and for each "shot"
 * step, --key presses Space at the given time and --input queues the steps
 * script.h describes. --seed fixes the dice (otherwise seeded from the clock,
 * as the original seeds them) and --quote picks the setup screen's quote. */

#include "game_dialogs.h"
#include "game_screen.h"
#include "game_world.h"
#include "scenario_load.h"
#include "load_game.h"
#include "opening.h"
#include "sound_device.h"
#include "script.h"
#include "start_screen.h"
#include "w2_music.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct {
    W2Screen *screen;
    const char *shots;
} Report;

static void on_stage(void *context, int stage, double ms)
{
    Report *r = context;
    static const char *names[] = {"", "logo shown", "logo cleared", "picture shown", "title landed",
                                  "sparkles done", "credits done", "black"};
    printf("stage %d %-14s %8.1f ms\n", stage, stage < 8 ? names[stage] : "credit page", ms);
    if (r->shots) {
        char path[600];
        snprintf(path, sizeof(path), "%s/stage%d.bmp", r->shots, stage);
        if (!w2_screenSaveBitmap(r->screen, path)) fprintf(stderr, "Cannot write %s\n", path);
    }
}

static int has_game(const char *folder)
{
    char path[600];
    snprintf(path, sizeof(path), "%s/START/SSG.PCK", folder);
    FILE *f = fopen(path, "rb");
    if (f) fclose(f);
    return f != NULL;
}

static const char *find_install(const char *given, char *buffer, size_t size)
{
    if (given) return given;
    const char *env = getenv("W2_CLASSIC_INSTALL");
    if (env && *env) return env;
#ifdef _WIN32
    DWORD n = GetModuleFileNameA(NULL, buffer, (DWORD)size);
    if (n && n < size) {
        char *slash = strrchr(buffer, '\\');
        if (slash) *slash = 0;
        if (has_game(buffer)) return buffer;
    }
#else
    (void)buffer;
    (void)size;
#endif
    return ".";
}

static const char usage[] =
    "Usage: WAR2 [INSTALL] [SAVE] [--headless] [--no-opening] [--shots DIR] [--key MS] [--input SCRIPT]\n"
    "            [--seed N] [--quote N] [--dialog SPEC] [--saves DIR]\n"
    "       WAR2 [INSTALL] --ai-only [--headless] [--ai-turns N] [--seed N]\n";

static int16_t ai_service(W2cTurn *turn, W2cTurnEvent event, int16_t arg)
{
    switch (event) {
    case W2C_ROLL_DIPLOMACY: return w2c_gameRoll(NULL, arg, 0);
    case W2C_ROLL_SIDE: return w2c_gameRoll(NULL, arg, -1);
    case W2C_ROLL_RECRUIT_OFFSET: return w2c_gameRoll(NULL, arg, -2);
    case W2C_POLL_SOUND:
        /* Called immediately after nextSide, even if a conquest cleared the flag. */
        turn->stop_after_computer = 1;
        break;
    default: break;
    }
    return 0;
}

static int ai_world(const char *install, W2cNewGame *game)
{
    W2cGame *g = &w2c_game;
    char prefix[512], army[512];
    if (strlen(install) + sizeof("/TERRAIN0/ARMYTYPE.DAT") > sizeof(army)) return 0;
    snprintf(prefix, sizeof(prefix), "%s/ERYTHEA/ERYTHEA", install);
    snprintf(army, sizeof(army), "%s/TERRAIN0/ARMYTYPE.DAT", install);
    strcpy(game->record.scenario, "ERYTHEA");
    if (!w2c_newGameLoad(install, game) || !w2c_gameAllocate() ||
        !w2c_gameReadFile(army, g->types, sizeof(g->types)) ||
        !w2c_gameReadScenarioFile(prefix, ".MAP", g->tiles, W2C_GAME_CELLS * sizeof(*g->tiles)) ||
        !w2c_gameReadScenarioFile(prefix, ".RD", g->overlay, W2C_GAME_CELLS) ||
        !w2c_gameReadItems(prefix)) return 0;
    /* The loader requires a local seat at the stored current side. Hand it
       to the same Warlord as the other seven before the first turn. */
    int local = w2c_scnWord(game, 0x110);
    if ((unsigned)local >= W2C_SIDES) return 0;
    for (int i = 0; i < W2C_SIDES; ++i) {
        if (!game->sides[i].in_play) return 0;
        game->sides[i].controller = i == local ? W2C_HUMAN : W2C_COMPUTER;
        game->sides[i].level = W2C_WARLORD;
        game->sides[i].leader = 0;
    }
    w2c_newGameEncodeSides(game);
    memcpy(g->scenario, game->scenario_data, sizeof(g->scenario));
    g->random_state = game->random_state;
    g->service = ai_service;
    if (!w2c_gameConnect(W2C_CLASSIC_102A, 0, 1, army)) return 0;
    g->scenario[0xd0 + 2 * local] = W2C_COMPUTER;
    g->turn.levels[local] = W2C_COMPUTER;
    memcpy(g->computer.card[local], g->computer.card[local ^ 1], W2C_CARD_BYTES);
    w2c_initComputerPlayer(&g->turn, local);
    for (int side = 0; side < W2C_SIDES; ++side)
        if (!g->turn.active[side] || g->turn.levels[side] != W2C_COMPUTER ||
            g->computer.personality[side] != W2C_WARLORD) return 0;
    W2cStartup start = {&g->turn, g->cities, g->defence, g->types, 0, w2c_gameRoll, NULL};
    for (int i = 0; i < g->rules.city_count; ++i)
        g->new_world.region[i] = g->scenario[0x157d + 65 * i + 47];
    w2c_allocateCityRegions(&start, &g->new_world);
    return 1;
}

/* A 1.02a march can reach a different city on its way to the order's
   destination. The worker yields to the combat controller in that case.
   Resolve the actual contact and finish this side without replaying income. */
static int ai_contact(W2cGame *g)
{
    W2cComputer *ai = &g->computer;
    W2cTurn *t = &g->turn;
    int city = w2c_getCityAt(t, ai->encounter_target);
    if (ai->encounter_result != 5 || city < 0 ||
        g->selection.leader != g->armies + ai->encounter_army) return 0;
    int former = g->cities[city].owner;
    if (!w2c_fightComputerCity(t, city)) return 0;
    ai->encounter_result = 0;
    if (g->cities[city].owner == g->rules.current_side) w2c_computerConquest(t, city, former);
    w2c_computerProduction(t);
    w2c_vectorPlanProduction(t);
    w2c_scoreDiplomacy(t);
    if (g->rules.hidden_map) w2c_saveSideExploration(t);
    g->selection.leader = NULL;
    memset(g->selection.armies, 0, sizeof(g->selection.armies));
    t->selected_hero = NULL;
    w2c_nextSide(t);
    return 1;
}

static int ai_only(const char *install, W2cNewGame *game, int rounds)
{
    if (!ai_world(install, game)) {
        fputs("Cannot start Erythea with eight Warlords.\n", stderr);
        return 1;
    }
    W2cGame *g = &w2c_game;
    W2cTurn *t = &g->turn;
    int complete = 0, alive = 0;
    while (complete < rounds) {
        int side = g->rules.current_side;
        t->stop_after_computer = 1;
        w2c_turnLoop(t);
        if ((g->computer.encounter_result && !ai_contact(g)) ||
            (side == g->rules.current_side && t->round == complete + 1)) {
            fprintf(stderr, "AI turn interrupted at round %u, side %d.\n", (unsigned)t->round, side);
            return 1;
        }
        if (t->round == complete + 1) continue;
        ++complete;
        w2c_countCitiesOwned(t);
        alive = 0;
        for (int i = 0; i < W2C_SIDES; ++i) alive += t->active[i] && t->cities_owned[i] > 0;
        if (alive <= 1 || t->game_over) break;
    }
    printf("Warlords II Classic AI-only: turn=%d alive=%d\n", complete, alive);
    return 0;
}

static long number(const char *arg)
{
    if (!*arg || strspn(arg, "0123456789") != strlen(arg)) return -1;
    long value = strtol(arg, NULL, 10);
    return value <= 65535 ? value : -1;
}

/* The choices the game screen starts from. */
static void report_game(const W2cNewGame *game)
{
    static const char *const level[] = {"Knight", "Lord", "Warlord", "not playing"};
    if (game->from_save)
        printf("saved game %d loaded: %s (%s)\n", game->save_slot, game->record.name, game->record.folder);
    else
        printf("new game: %s (%s)%s\n", game->record.name, game->record.folder,
           game->random_map ? ", random map" : "");
    for (int i = 0; i < W2C_SIDES; ++i) {
        const W2cSideChoice *side = &game->sides[i];
        if (!side->in_play) continue;
        printf("  side %d %-20s %s %s, leader %d\n", i, side->name,
               side->controller == W2C_HUMAN ? "human" : "computer",
               side->controller == W2C_HUMAN ? "" : level[side->level & 3], side->leader);
    }
    printf("  options");
    for (int i = 0; i < W2C_GAME_OPTIONS; ++i) printf(" %d", game->options[i]);
    printf("\n");
}

/* The start screen and the games it starts; New Game's OK comes back to it. */
static int play(W2cUi *ui, W2cNewGame *game, int headless, W2cStartResult result)
{
    static const char *outcome[] = {"quit", "closed", "a data file is missing", "left for a new game"};
    static const char *ended[] = {"quit", "closed", "a data file is missing", "left for a new game"};
    for (;;) {
        printf("start screen %s at %.1f ms\n", outcome[result], w2_screenMillis(ui->screen));
        if (result != W2C_START_GAME) return result == W2C_START_MISSING;
        report_game(game);
        W2cGameResult r = w2c_runGame(ui, game);
        printf("game screen %s at %.1f ms\n", ended[r], w2_screenMillis(ui->screen));
        if (r != W2C_GAME_NEW) return r == W2C_GAME_MISSING;
        game->from_save = 0;
        result = w2c_runStartScreen(ui, game, !headless);
    }
}

static int start_screen(W2Screen *screen, const char *install, W2cScript *script, int headless,
                        W2cNewGame *game, const char *dialog, const char *saves, const char *save)
{
    static W2cUi ui;
    if (!w2c_uiOpen(&ui, screen, install)) {
        fprintf(stderr, "Cannot read the start screen's data in %s.\n", install);
        return 1;
    }
    ui.text.random = &game->random_state;
    if (saves) ui.saves = saves;
    ui.tick = w2c_scriptTick;
    ui.tick_context = script;
    ui.stop_ms = (script->last_ms > w2_screenMillis(screen) ? script->last_ms : w2_screenMillis(screen)) + 500;
    /* The game's music and samples (sound_device.h); a headless run stays silent. */
    if (!headless) w2c_soundOpen(install, ui.saves, &ui.text, w2c_game.scenario + 0xd0);
    if (dialog) {
        W2cScreenResult r = w2c_dialogProof(&ui, game, dialog);
        if (!headless) w2c_soundClose();
        w2c_uiClose(&ui);
        return r == W2C_SCREEN_MISSING;
    }
    W2cStartResult result;
    if (save) {
        result = w2c_loadSavedFile(game, save, -1) ? W2C_START_GAME : W2C_START_MISSING;
        if (result == W2C_START_MISSING) fprintf(stderr, "Cannot read the saved game %s.\n", save);
    } else result = w2c_runStartScreen(&ui, game, !headless);
    int status = play(&ui, game, headless, result);
    if (!headless) w2c_soundClose();
    w2c_uiClose(&ui);
    return status;
}

int main(int argc, char **argv)
{
    const char *given = NULL, *save = NULL, *shots = NULL, *input = NULL, *dialog = NULL, *saves = NULL;
    int headless = 0, opening = 1, computers = 0, rounds = 0;
    double key_at = -1;
    static W2cNewGame game;
    long seed = -1;
    game.quote = -1;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (!strcmp(argv[i], "--no-opening")) opening = 0;
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) shots = argv[++i];
        else if (!strcmp(argv[i], "--key") && i + 1 < argc) key_at = atof(argv[++i]);
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) input = argv[++i];
        else if (!strcmp(argv[i], "--ai-only")) computers = 1;
        else if (!strcmp(argv[i], "--ai-turns") && i + 1 < argc) {
            rounds = (int)number(argv[++i]);
            if (rounds < 1 || rounds >= 65535) {
                fputs("Use --ai-turns 1 to 65534.\n", stderr);
                return 2;
            }
        } else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            seed = number(argv[++i]);
            if (seed < 0) {
                fputs("Use --seed 0 to 65535.\n", stderr);
                return 2;
            }
        }
        else if (!strcmp(argv[i], "--quote") && i + 1 < argc) game.quote = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dialog") && i + 1 < argc) dialog = argv[++i];
        else if (!strcmp(argv[i], "--saves") && i + 1 < argc) saves = argv[++i];
        else if (argv[i][0] != '-' && !given) given = argv[i];
        else if (argv[i][0] != '-' && !save) save = argv[i];
        else {
            fputs(usage, stderr);
            return 2;
        }
    }
    if ((rounds && !computers) || (computers && (save || dialog || input || shots || key_at >= 0))) {
        fputs(usage, stderr);
        return 2;
    }
    char buffer[600];
    const char *install = find_install(given, buffer, sizeof(buffer));
    if (!has_game(install)) {
        fprintf(stderr, "No Warlords II Classic installation at %s (START\\SSG.PCK is missing).\n", install);
        return 1;
    }
    w2c_srand(&game.random_state, (uint16_t)(seed >= 0 ? seed : (long)time(NULL)));
    if (computers) return ai_only(install, &game, rounds ? rounds : 10);
    W2Screen *screen = w2_screenOpen("Warlords II", headless);
    if (!screen) {
        fprintf(stderr, "Cannot open the game window.\n");
        return 1;
    }
    W2cScript script;
    if (!w2c_scriptLoad(&script, screen, input, shots)) {
        w2_screenClose(screen);
        return 2;
    }
    if (key_at >= 0) w2_screenQueueKey(screen, ' ', key_at);
    /* WAR2.BAT runs START.EXE only when no saved game is named. */
    W2cOpeningResult result = W2C_OPENING_SKIPPED;
    if (opening && !save) {
        if (headless) {
            char path[600];
            W2Song song;
            snprintf(path, sizeof(path), "%s/START/RANIM.XMI", install);
            if (w2_songLoadXmi(&song, path)) {
                printf("opening music: %zu events, %.1f s\n", song.count, song.ticks / 120.0);
                w2_songFree(&song);
            } else printf("opening music: cannot read %s\n", path);
        }
        Report report = {screen, shots};
        W2cOpeningHooks hooks = {on_stage, &report};
        result = w2c_playOpening(screen, install, &hooks);
        static const char *outcome[] = {"finished", "skipped", "window closed", "a START file is missing"};
        printf("opening %s at %.1f ms\n", outcome[result], w2_screenMillis(screen));
    }
    int status = result == W2C_OPENING_MISSING;
    if (result != W2C_OPENING_CLOSED && !status) status = start_screen(screen, install, &script, headless, &game, dialog, saves, save);
    w2_screenClose(screen);
    return status;
}
