/* Automated AI-vs-AI batch mode for Warlords II Deluxe (w2dplay --ai-only).
 * Runs all present sides as Computer Warlords through the live Deluxe engine
 * for N rounds (or until <= 1 side remains) and prints a one-line summary. */
#include "dlane_fe.h"
#include "saved_city.h"
#include "saved_player.h"
#include "computer_cities.h"
#include "computer_neutral.h"
#include "first_turn.h"
#include "scenario.h"
#include "scenario_world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void put_le16(uint8_t *p, int16_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
}

int w2d_stepComputerTurn(W2DSavedCitySession *s, const char *install)
{
    W2DSavedPlayer *p = s->player;
    if (!p) return 0;
    if (p->turn_dialog != W2D_COMPUTER_OPENING)
        p->turn_dialog = W2D_COMPUTER_OPENING;
    if (w2d_beginComputerOpening(s, install)) {
        if (w2d_prepareComputerHeroOrder(s) && w2d_orderComputerHeroToSite(s)) {
            if (p->turn_dialog == W2D_COMPUTER_SITE_ARRIVAL)
                w2d_finishComputerSiteArrival(s);
        }
        if (p->turn_dialog != W2D_COMPUTER_POST_PRODUCTION) {
            p->turn_dialog = W2D_COMPUTER_HERO_ORDERED;
            if (w2d_processStandingArmyOrders(s) && w2d_evaluateComputerCities(s)) {
                W2DNeutralOrder order;
                int dispatch = w2d_beginNeutralCityOrder(s, &order);
                if (dispatch == 1) {
                    int guard = 0;
                    while (p->turn_dialog == W2D_COMPUTER_NEUTRAL_BATTLE && guard++ < 16) {
                        if (w2d_fightNeutralCity(s, &order) < 0) break;
                        if (!w2d_continueNeutralOrder(s, &order)) break;
                    }
                    w2d_finishNeutralCityOrders(s, &order);
                }
                w2d_processComputerProduction(s);
            }
        }
    }
    p->turn_dialog = W2D_COMPUTER_POST_PRODUCTION;
    return 1;
}

static int count_alive_sides(const W2DSavedCitySession *s, int *total_cities, int *total_armies)
{
    int has_city[8] = {0}, has_army[8] = {0};
    int cities = 0, armies = 0;
    for (int i = 0; i < s->game.city_count; ++i) {
        int owner = s->game.cities[i].bytes[21];
        if (owner >= 0 && owner < 8) { has_city[owner] = 1; ++cities; }
    }
    for (int i = 0; i < s->map.army_count; ++i) {
        int owner = s->map.armies[i].owner;
        if (owner >= 0 && owner < 8) { has_army[owner] = 1; ++armies; }
    }
    int alive = 0;
    for (int i = 0; i < 8; ++i)
        if (has_city[i] || has_army[i]) ++alive;
    if (total_cities) *total_cities = cities;
    if (total_armies) *total_armies = armies;
    return alive;
}

int w2d_isAiOnlyRequest(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
        if (!strcmp(argv[i], "--ai-only")) return 1;
    return 0;
}

int w2d_runAiOnly(int argc, char **argv)
{
    const char *install = NULL;
    const char *folder = "ERYTHEA";
    int ai_turns = 10;
    uint32_t seed = 1u;
    int got_folder = 0;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--ai-only") || !strcmp(argv[i], "--headless") || !strcmp(argv[i], "--new"))
            continue;
        else if (!strcmp(argv[i], "--ai-turns") && i + 1 < argc)
            ai_turns = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc)
            seed = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (argv[i][0] != '-' && !install)
            install = argv[i];
        else if (argv[i][0] != '-' && !got_folder) {
            folder = argv[i];
            got_folder = 1;
        }
    }
    if (!install) install = getenv("W2_DELUXE_INSTALL");
    if (!install) install = ".";
    if (ai_turns < 1) ai_turns = 1;

    static const uint8_t defaults[11] = {0,0,0,0,1,0,15,0,0,1,0};
    W2DScenario *sc = (W2DScenario *)calloc(1, sizeof(*sc));
    W2DSavedCitySession *s = (W2DSavedCitySession *)calloc(1, sizeof(*s));
    if (!sc || !s) {
        free(sc);
        free(s);
        return 1;
    }

    int rc = 1;
    if (!w2d_openScenario(install, folder, sc)) {
        fprintf(stderr, "Cannot open Deluxe scenario %s in %s.\n", folder, install);
        goto cleanup;
    }
    /* Start side 0 as human for w2d_enterFirstSide, all other present sides as Computer Warlord
     * (mode 2, control 1; mode 3 means Off in scenario setup), then flip side 0 to Warlord. */
    for (int i = 0; i < 8; ++i) {
        if (w2d_savedWord(sc->state + 0x137 + 2 * i)) {
            put_le16(sc->state + 0xc0 + 2 * i, i == 0 ? 0 : 2);
            put_le16(sc->state + 0xd0 + 2 * i, i == 0 ? 0 : 1);
            put_le16(sc->state + 0xf0 + 2 * i, 0);
        }
    }
    if (!w2d_acceptScenarioSides(sc, defaults) || !w2d_startWorld(install, sc, s, seed, 0) || !s->player) {
        fprintf(stderr, "Failed to initialize Deluxe world for %s (seed %u).\n", folder, seed);
        goto cleanup;
    }
    s->levels[0] = 3;
    s->player->modes[0] = 2;
    put_le16(s->player->state + 0xc0, 2);
    put_le16(s->player->state + 0xd0, 1);
    s->player->turn_dialog = W2D_COMPUTER_OPENING;

    int max_steps = ai_turns * 8 + 16;
    for (int step = 0; step < max_steps; ++step) {
        if (s->turn > ai_turns) break;
        if (w2d_savedWord(s->player->state + 0x15b)) break;
        if (count_alive_sides(s, NULL, NULL) <= 1) break;

        w2d_stepComputerTurn(s, install);
        if (!w2d_endScenarioTurn(s)) {
            /* Advance manually if end_local_turn stopped on a non-standard handoff. */
            int next_side = (s->world.side + 1) & 7;
            if (next_side <= s->world.side) s->turn++;
            s->world.side = (int16_t)next_side;
            s->player->turn_dialog = W2D_COMPUTER_OPENING;
        }
    }

    int cities = 0, armies = 0;
    int alive = count_alive_sides(s, &cities, &armies);
    printf("Warlords II Deluxe AI-only: scenario=%s seed=%u turn=%d alive=%d cities=%d armies=%d\n",
           folder, seed, s->turn > ai_turns ? ai_turns : s->turn, alive, cities, armies);
    rc = 0;

cleanup:
    if (s->player) w2d_freeSavedCitySession(s);
    w2d_freeScenario(sc);
    free(s);
    free(sc);
    return rc;
}
