/* Local Deluxe game. The network messages the original sends to itself
   dispatch synchronously to the Lane 10 setup handlers. */
#include "dlane_fe.h"
#include "dlane6_ui.h"
#include "saved_player.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

static uint8_t save_name[9], name_buffer[20];
static int next_message;

int16_t w2d_l10_player(void) { return 0; }
int16_t w2d_l10_peers(void) { return 1; }
void w2d_l10_notify(void) { fe.redraw = 1; }
void w2d_l10_redraw(void) { fe.redraw = 1; }
void w2d_l10_capture(void) { if (!fe_shot("capture")) fe.failed = 1; }
void w2d_l10_quit(void) { fe.page = FE_EXIT; }
int16_t w2d_l10_equals(uint8_t *value, uint32_t other) { (void)other; return *value != 0; }
void w2d_l10_restore(int16_t x, int16_t y, int16_t right, int16_t bottom)
{
    (void)x; (void)y; (void)right; (void)bottom;
    fe.redraw = 1;
}
void w2d_l10_levelAnim(int16_t side, int16_t from, int16_t to)
{
    int16_t x, y;
    w2d_animateSetupLevel(side, from, to, &x, &y);
    fe.dirty[side] = 1;
}
void w2d_l10_stringState(int16_t id) { (void)id; fe.redraw = 1; }
void w2d_l10_cursor(int16_t id) { (void)id; }
void w2d_l10_lower(uint8_t *name)
{
    for (; *name; ++name) *name = (uint8_t)tolower(*name);
}
uint16_t w2d_l10_length(uint8_t *name) { return (uint16_t)strlen((char *)name); }
int16_t w2d_l10_command(int16_t item) { return w2d_startupCommand(item); }

/* No network, audio, persisted preferences or menu dialogs in this path. */
uint8_t w2d_l10_playing(void) { return 0; }
void w2d_l10_music(int16_t cue) { (void)cue; }
void w2d_l10_cue(int16_t track) { (void)track; }
void w2d_l10_chord(void) { fe.busy = 0; }
void w2d_l10_saveOptions(void) {}
void w2d_l10_resetPlans(void) { /* Initialised by w2d_startWorld, once. */ }
void w2d_l10_random(void) {}
void w2d_l10_about(void) {}
void w2d_l10_settings(void) {}
void w2d_l10_shortcuts(int16_t page) { (void)page; }
void w2d_l10_load(int16_t maps) { (void)maps; }
void w2d_l10_help(int16_t screen, int16_t *event) { (void)screen; (void)event; }
void w2d_l10_preset(int16_t preset, uint32_t options) { (void)preset; (void)options; }
uint8_t w2d_l10_matches(int16_t preset, uint32_t options) { (void)preset; (void)options; return 0; }
void w2d_l10_options(uint32_t options) { (void)options; }
uint8_t w2d_l10_edit(uint32_t title, uint32_t a, uint32_t b, uint8_t *value,
                     int16_t flag, int16_t limit, int16_t width)
{
    (void)title; (void)a; (void)b; (void)value; (void)flag; (void)limit; (void)width;
    return 0;
}

void w2d_l10_sendName(int16_t type, uint8_t *data, int16_t size)
{
    int16_t message[2] = {0}, depth = 0;
    if (size != 4 && size != 2) return;
    memcpy(message, data, (size_t)size);
    if (type == 68)
        w2d_msgSetupLevel(0, message[0], message[1], fe.mode, fe.control, fe.owners, &depth);
    if (type == 70) w2d_msgSetupEnhance(message[0], message[1], fe.enhance);
    if (type == 71)
        w2d_msgSetupGreatest(message[0], &fe.greatest, fe.mode, fe.control, &fe.network, &depth);
}

void w2d_l10_send(int16_t type, uint32_t data, int16_t size)
{
    (void)data; (void)size;
    next_message = type;
}

void w2d_l10_begin(int16_t fresh)
{
    (void)fresh;
    if (!fe_installArmy() || !w2d_startWorld(fe.root, &fe.scenario, &fe.session, fe.seed, 0) ||
        !fe.session.player) fe.failed = 1;
    else fe.page = FE_MAP;
}

void w2d_l10_notifyReady(void)
{
    uint8_t *state = fe.scenario.state;
    for (int i = 0; i < 8; ++i) {
        memcpy(state + 0xc0 + 2*i, &fe.mode[i], 2);
        memcpy(state + 0xd0 + 2*i, &fe.control[i], 2);
        memcpy(state + 0xf0 + 2*i, &fe.enhance[i], 2);
    }
    w2d_beginScenario(state, fe.options, save_name, &fe.network);
}

void w2d_l10_initSetup(void) { fe.busy = 1; }
void w2d_l10_loadSets(void) { fe_readSetDefaults(); }
void w2d_l10_loadArt(void) { fe.redraw = 1; }
void w2d_l10_page(int16_t group, uint32_t name) { (void)group; (void)name; }
void w2d_l10_palette(int16_t group, int16_t id, uint32_t buffer)
{
    (void)group; (void)id; (void)buffer;
    w2d_xSetPalette(&fe.palette.colors[0][0]);
}
void w2d_l10_screen(int16_t id, uint32_t phase, uint32_t draw, uint32_t event,
                    uint32_t legal, uint32_t cursor)
{
    (void)phase; (void)draw; (void)event; (void)legal; (void)cursor;
    fe.page = id == 2 ? FE_START : FE_SETUP;
    fe.redraw = 1;
}
void w2d_l10_menuItem(int16_t id, int16_t enabled)
{
    if (id == 7) fe.canReturn = enabled;
    if (id == 12) fe.canQuit = enabled;
}
void w2d_l10_panels(void) { w2d_initSetupPanels(fe.present); }
void w2d_l10_menu(int16_t id, int16_t enabled) { (void)id; (void)enabled; }
int16_t w2d_l10_saveCount(int16_t maps) { (void)maps; return 0; }
void w2d_l10_bar(int16_t redraw) { if (redraw) fe.redraw = 1; }
void w2d_l10_prepare(int16_t state) { fe.busy = state != 0; }
void w2d_l10_flush(void) { fe.pressed = 0; }
void w2d_l10_preview(void) { fe.redraw = 1; }
void w2d_l10_title(void) { fe.redraw = 1; }
void w2d_l10_show(int16_t id) { (void)id; fe.redraw = 1; }
void w2d_l10_update(void) { fe.redraw = 1; }
void w2d_l10_setupScreen(void)
{
    w2d_openSetupScreen(fe.dirty, fe.lastMode, fe.lastControl, fe.lastEnhance, &fe.busy, &fe.network);
}
uint8_t w2d_l10_loadScenario(int16_t progress)
{
    (void)progress;
    char folder[9];
    W2DScenario *s = &fe.scenario;
    w2d_freeScenario(s);
    if (!w2d_assetDirectoryName(folder, (char *)fe.current+60, 8) ||
        !w2d_openScenario(fe.root, folder, s) || !fe_readSetDefaults()) {
        fprintf(stderr, "Cannot open scenario %.20s.\n", (char *)fe.current);
        fe.failed = 1;
        return 0;
    }
    return 1;
}

void w2d_l10_loadOptions(void)
{
    W2DScenario *s = &fe.scenario;
    static const uint8_t defaults[11] = {0,0,0,0,1,0,15,0,0,1,0};
    memcpy(fe.options, defaults, sizeof(defaults));
    for (int i = 0; i < 8; ++i) {
        fe.present[i] = w2d_savedWord(s->state + 0x137 + 2*i);
        fe.owners[20*i] = 0;
        fe.control[i] = w2d_savedWord(s->state + 0xd0 + 2*i) != 0;
        fe.mode[i] = fe.control[i] ? w2d_savedWord(s->state + 0xc0 + 2*i) : 2;
        if ((unsigned)fe.mode[i] > 3) fe.mode[i] = 2;
        fe.enhance[i] = 0;
        fe.pending[i] = 1;
    }
    fe.greatest = 0;
}

void fe_openSetup(void)
{
    uint8_t ready, preset[11] = {0};
    int16_t bank = 0, pal = 1, tutorial = 0;
    w2d_openSetup(0, 1, 0, fe.pending, &ready, &tutorial, preset, fe.options, &bank, &pal);
    if (!ready) fe.failed = 1;
}

void w2d_l10_newGame(int16_t fresh, int16_t read, int16_t kind)
{
    (void)fresh; (void)read; (void)kind;
    fe_openSetup();
}

static void dispatch(int id)
{
    int16_t event[4] = {9, (int16_t)id, 0, 0};
    if (id < 0) { fe.page = FE_EXIT; return; }
    if (fe.page == FE_START) {
        if (id == 9) { event[0] = 10; event[1] = 12; }
        w2d_startupEvent(event, &fe.busy, &fe.network, save_name, name_buffer);
    } else if (fe.page == FE_SETUP) {
        if (id == 60) { event[0] = 10; event[1] = 7; }
        if (id >= 50 && id < 50+SET_COUNT) { fe_sets(id-50); return; }
        int16_t message[2], value, rename[12];
        w2d_setupEvent(event, &fe.busy, &fe.network, &fe.mail, fe.present, fe.mode, fe.control,
                       fe.enhance, fe.owners, fe.scenario.state, fe.dirty, fe.lastMode, fe.lastControl,
                       fe.lastEnhance, message, &value, rename);
    } else fe_list(id);
    if (next_message == 53) {
        uint8_t startup = 1;
        int16_t depth = 0;
        w2d_startScenario(&depth, &startup);
    } else if (next_message == 65) w2d_msgSetupBegin(0, fe.pending, &fe.host);
    else if (next_message == 66) fe.page = FE_START;
    next_message = 0;
}

int w2d_frontRequest(int argc, char **argv)
{
    if (argc == 1) return 1;
    for (int i = 1; i < argc; ++i)
        if (!strcmp(argv[i], "--headless") || !strcmp(argv[i], "--front-end")) return 1;
    return GetFileAttributesA(argv[1]) != INVALID_FILE_ATTRIBUTES &&
           (GetFileAttributesA(argv[1]) & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static int load_start(const char *folder)
{
    if (w2d_loadGamePalette(fe.root, 1, &fe.palette)) return 0;
    w2d_xSetPalette(&fe.palette.colors[0][0]);
    /* The GOG installation already has combined indexes. Keep first clear
       so startup never runs the CD/local index merge and write pass. */
    uint8_t active = 0, chosen = 0, first = 0;
    uint32_t cd[5] = {0}, local[5] = {0};
    w2d_openStartup(1, &active, &chosen, &first, fe.owners, fe.record, fe.current,
                    (uint8_t *)folder, &fe.network, &fe.busy, cd, local);
    return active && fe.current[20] && !w2d_l10_compareNames((uint8_t *)folder, fe.current+20);
}

int w2d_runFrontEnd(int argc, char **argv)
{
    int headless = 0;
    const char *folder = NULL;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (!strcmp(argv[i], "--front-end") || !strcmp(argv[i], "--new")) continue;
        else if (!strcmp(argv[i], "--shots") && i+1 < argc) fe.shots = argv[++i];
        else if (argv[i][0] != '-' && !fe.root) fe.root = argv[i];
        else if (argv[i][0] != '-' && !folder) folder = argv[i];
        else {
            fputs("Usage: w2dplay [INSTALL] [SCENARIO] [--headless] [--shots DIR]\n", stderr);
            return 2;
        }
    }
    if (!fe.root) fe.root = getenv("W2_DELUXE_INSTALL");
    if (!fe.root) fe.root = ".";
    fe.seed = headless ? 1u : (uint32_t)time(NULL);
    fe.screen = w2_screenOpen("Warlords II Deluxe", headless);
    if (!fe.screen || !load_start(folder ? folder : "ERYTHEA")) fe.failed = 1;
    if (headless && !fe.failed) {
        /* Press New Scenario with the mouse. Navigate and accept through the
           same SAGE shortcut and message paths as interactive play. */
        W2Event e = {W2_EVENT_LEFT_DOWN, 0, 120, 162};
        w2_screenQueueEvent(fe.screen, &e, 0);
        e.type = W2_EVENT_LEFT_UP;
        w2_screenQueueEvent(fe.screen, &e, 0);
        const int keys[] = {13, 13, '1', '1', '1', '1', '1',
                            'a', W2_KEY_DOWN, 27, 'a', 13, 'c', 13, 's', 13, 't', 13, 13};
        for (size_t i = 0; i < sizeof(keys)/sizeof(keys[0]); ++i)
            w2_screenQueueKey(fe.screen, keys[i], 0);
    }
    while (!fe.failed && fe.page < FE_MAP) {
        if (fe.redraw) fe_draw();
        if (!fe.failed) {
            dispatch(fe_input());
            fe.redraw = 1;
        }
    }
    if (!fe.failed && fe.page == FE_MAP && !fe_map()) fe.failed = 1;
    if (fe.failed) fprintf(stderr, "Deluxe front end failed at screen %d in %s.\n", fe.page, fe.root);
    if (fe.session.player) w2d_freeSavedCitySession(&fe.session);
    w2d_freeScenario(&fe.scenario);
    w2_screenClose(fe.screen);
    return fe.failed;
}
