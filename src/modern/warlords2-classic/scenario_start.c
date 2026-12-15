/* Console adapter for the recovered Classic city setup and opening human turn. */
#include "game_world.h"
#include "scenario_console.h"
#ifdef _WIN32
#include "board_window.h"
#include <io.h>
#endif
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static W2cGame *const g = &w2c_game;
static int choice = -1, chosen_city = -1;

static void order_notice(W2cSelection *unused, W2cOrderEvent notice)
{
    (void)unused;
    if (notice == W2C_ORDER_REJECTED)
        puts("No route.");
}

static int16_t service(W2cTurn *t, W2cTurnEvent event, int16_t arg)
{
    if (event == W2C_SHOW_ARMIES_SUNK)
        printf("%d %s sank.\n", arg, arg == 1 ? "army" : "armies");
    if (event == W2C_SHOW_COMPUTER_BATTLE)
        w2c_consoleShowBattle();
    if (event == W2C_ROLL_DIPLOMACY)
        return w2c_gameRoll(NULL, arg, 0);
    if (event == W2C_ROLL_SIDE)
        return w2c_gameRoll(NULL, arg, -1);
    if (event == W2C_ROLL_RECRUIT_OFFSET)
        return w2c_gameRoll(NULL, arg, -2);
    if (event == W2C_OPEN_HOME_PRODUCTION) {
        int side = g->rules.current_side, city = w2c_getCityAt(t, t->home[side]);
        if (city < 0 || g->cities[city].owner != side)
            return 0;
        printf("Round %u, side %d, home %.*s, treasury %d\n", (unsigned)t->round, side, 16,
               (char *)(g->scenario + 0x157d + 65 * city + 4), t->gold[side]);
        uint8_t row[W2C_TYPE_BYTES];
        for (int j = 0; j < 4 && g->production[city].units[j] >= 0; ++j) {
            w2c_armytypeLookup(g->types, g->production[city].units[j], row);
            printf("  Slot %d: %.*s, %d turn%s, strength %d, movement %d\n", j + 1, 20, (char *)(row + 2),
                   g->production[city].time[j], g->production[city].time[j] == 1 ? "" : "s",
                   g->production[city].strength[j], g->production[city].movement[j]);
        }
        if (choice >= 0 && g->production[city].units[choice] >= 0) {
            int16_t selected = g->production[city].current;
            w2c_selectCityProductionSlot(&g->production[city], (int16_t)choice, &selected);
            chosen_city = city;
            printf("Queued unit %d in slot %d; %d turn%s remaining.\n", g->production[city].current, choice + 1,
                   g->production[city].remaining, g->production[city].remaining == 1 ? "" : "s");
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 4 || (strcmp(argv[3], "1.02") && strcmp(argv[3], "1.02a") && strcmp(argv[3], "1.11"))) {
        fputs("Usage: W2START scenario-prefix|save-file armytype.dat 1.02|1.02a|1.11 [slot 1-4] [--seed N] [--quests] "
              "[--play] [--resume]"
#ifdef _WIN32
              " [--board|--console]"
#endif
              "\n",
              stderr);
        return 2;
    }
    int play = 0, saved = 0;
    uint16_t seed = 1;
    int enable_quests = 0;
#ifdef _WIN32
    int board_mode = 0;
#endif
    for (int i = 4; i < argc; ++i) {
        if (!strcmp(argv[i], "--play"))
            play = 1;
#ifdef _WIN32
        else if (!strcmp(argv[i], "--board"))
            board_mode = play = 1;
        else if (!strcmp(argv[i], "--console")) {
            board_mode = -1;
            play = 1;
        }
#endif
        else if (!strcmp(argv[i], "--resume"))
            saved = play = 1;
        else if (!strcmp(argv[i], "--quests"))
            enable_quests = 1;
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            char *tail;
            errno = 0;
            const char *arg = argv[++i];
            unsigned long n = strtoul(arg, &tail, 10);
            if (errno || !*arg || *tail || n > 65535UL) {
                fputs("Use seed 0 to 65535.\n", stderr);
                return 2;
            }
            seed = (uint16_t)n;
        } else if (argv[i][0] >= '1' && argv[i][0] <= '4' && !argv[i][1])
            choice = argv[i][0] - '1';
        else {
            fputs("Unrecognized option.\n", stderr);
            return 2;
        }
    }
    w2c_srand(&g->random_state, seed);
    g->service = service;
    g->notify = order_notice;
    if (!w2c_gameAllocate()) {
        fputs("Insufficient memory for the scenario.\n", stderr);
        return 1;
    }
    if (!w2c_gameReadFile(argv[2], g->types, sizeof(g->types)))
        return 1;
    if (saved) {
        if (!w2c_gameReadSave(argv[1])) {
            fputs("Unsupported or truncated Classic save.\n", stderr);
            return 1;
        }
    } else if (!w2c_gameReadScenarioFile(argv[1], ".SCN", g->scenario, sizeof(g->scenario)) ||
               !w2c_gameReadScenarioFile(argv[1], ".MAP", g->tiles, W2C_GAME_CELLS * sizeof(*g->tiles)) ||
               !w2c_gameReadScenarioFile(argv[1], ".RD", g->overlay, W2C_GAME_CELLS * sizeof(*g->overlay)) ||
               !w2c_gameReadItems(argv[1]))
        return 1;
    if (enable_quests)
        g->scenario[0x11e] |= 1;
    W2cSearchEdition edition = !strcmp(argv[3], "1.11") ? W2C_CLASSIC_111 : strcmp(argv[3], "1.02") ? W2C_CLASSIC_102A
                                                                                               : W2C_CLASSIC_102;
    if (!w2c_gameConnect(edition, saved, 0, argv[2])) {
        fputs("Unsupported Classic scenario or save.\n", stderr);
        return 1;
    }
    int count = 0;
    for (int i = 0; i < g->world.army_count; ++i)
        count += g->armies[i].owner != 255;
    printf("Classic %s: %d cities, %d %sarmies.\n", argv[3], g->rules.city_count, count,
           saved ? "" : "starting ");
    if (!saved)
        w2c_turnLoop(&g->turn);
    if (!saved && choice >= 0 && chosen_city < 0) {
        fputs("That production slot is unavailable.\n", stderr);
        return 1;
    }
    if (play) {
#ifdef _WIN32
        if (board_mode == 1 || (board_mode == 0 && _isatty(_fileno(stdin)))) {
            W2cBoardNames labels = {0};
            for (int i = 0; i < g->rules.city_count; ++i)
                memcpy(labels.city[i], g->scenario + 0x157d + 65 * i + 4, 16);
            for (int i = 0; i < W2C_UNIT_TYPES; ++i) {
                uint8_t row[W2C_TYPE_BYTES];
                w2c_armytypeLookup(g->types, (int16_t)i, row);
                memcpy(labels.unit[i], row + 2, 20);
            }
            return w2c_playBoardWindow(&g->turn, argv[2], &labels) ? 0 : 1;
        }
#endif
        w2c_consoleLoop();
    }
    return 0;
}
