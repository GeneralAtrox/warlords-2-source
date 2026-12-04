/* WAR2: the Windows program for Warlords II Classic. Like the original
 * WAR2.BAT it plays the opening unless a saved game is named on the command
 * line, then shows the start screen. The opening and the start screen are
 * rebuilt so far.
 *
 *   WAR2 [INSTALL] [SAVE] [--headless] [--no-opening] [--shots DIR]
 *        [--key MS] [--input SCRIPT]
 *
 * INSTALL is the Classic installation folder; without it the program uses
 * W2_CLASSIC_INSTALL, then its own folder. --headless runs on a virtual clock
 * with no window and ends half a second after the last scripted step,
 * --shots saves a BMP at the end of each opening stage and for each "shot"
 * step, --key presses Space at the given time and --input queues the steps
 * script.h describes. */

#include "opening.h"
#include "script.h"
#include "start_screen.h"
#include "w2_music.h"
#include <stdio.h>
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
    "Usage: WAR2 [INSTALL] [SAVE] [--headless] [--no-opening] [--shots DIR] [--key MS] [--input SCRIPT]\n";

static int start_screen(W2Screen *screen, const char *install, W2cScript *script, int headless)
{
    static W2cUi ui;
    if (!w2c_uiOpen(&ui, screen, install)) {
        fprintf(stderr, "Cannot read the start screen's data in %s.\n", install);
        return 1;
    }
    ui.tick = w2c_scriptTick;
    ui.tick_context = script;
    ui.stop_ms = (script->last_ms > w2_screenMillis(screen) ? script->last_ms : w2_screenMillis(screen)) + 500;
    W2cStartResult result = w2c_runStartScreen(&ui, !headless);
    static const char *outcome[] = {"quit", "closed", "a data file is missing"};
    printf("start screen %s at %.1f ms\n", outcome[result], w2_screenMillis(screen));
    w2c_uiClose(&ui);
    return result == W2C_START_MISSING;
}

int main(int argc, char **argv)
{
    const char *given = NULL, *save = NULL, *shots = NULL, *input = NULL;
    int headless = 0, opening = 1;
    double key_at = -1;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (!strcmp(argv[i], "--no-opening")) opening = 0;
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) shots = argv[++i];
        else if (!strcmp(argv[i], "--key") && i + 1 < argc) key_at = atof(argv[++i]);
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) input = argv[++i];
        else if (argv[i][0] != '-' && !given) given = argv[i];
        else if (argv[i][0] != '-' && !save) save = argv[i];
        else {
            fputs(usage, stderr);
            return 2;
        }
    }
    char buffer[600];
    const char *install = find_install(given, buffer, sizeof(buffer));
    if (!has_game(install)) {
        fprintf(stderr, "No Warlords II Classic installation at %s (START\\SSG.PCK is missing).\n", install);
        return 1;
    }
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
    if (save) printf("Loading %s is not rebuilt yet; showing the start screen.\n", save);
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
    if (result != W2C_OPENING_CLOSED && !status) status = start_screen(screen, install, &script, headless);
    w2_screenClose(screen);
    return status;
}
