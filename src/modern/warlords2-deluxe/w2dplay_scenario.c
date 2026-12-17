#include "saved_city.h"
#include "saved_player.h"
#include "dlane_fe.h"

#include "scenario.h"
#include "scenario_world.h"
#include "scenario_garrison.h"
#include "first_turn.h"
#include "tutorial.h"
#ifdef _WIN32
#include "map_window.h"
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void show_tutorial(void *context, int page)
{
    if (!w2d_writeTutorialPage((const char *)context,page,stdout))
        fprintf(stderr,"Unable to read tutorial page %d from this installation.\n",page);
}

int w2d_startWorld(const char *install, W2DScenario *s, W2DSavedCitySession *session, uint32_t clock_seconds,
                   int console)
{
    if (!w2d_initializeScenarioStrategy(s,clock_seconds)) {
        fputs("Unable to allocate the players' strategy records.\n",stderr);
        return 0;
    }
    uint8_t *pool = NULL;
    size_t length = 0;
    FILE *f = w2d_openScenarioItemPool(install,s);
    if (f) {
        pool = (uint8_t *)malloc(1304);
        if (pool) length = fread(pool,1,1304,f);
        fclose(f);
        if (!pool) return 0;
    }
    W2DArmy *armies = (W2DArmy *)calloc(1000,sizeof(W2DArmy));
    uint32_t seed = 0;
    int ok = armies && w2d_beginScenarioWorld(s,pool,length,&seed,armies);
    if (ok && console) {
        int rich = 0, treasures = 0;
        for (int i = 0; i < w2d_savedWord(s->state + 0x80f); ++i)
            rich += w2d_savedWord(s->state + 0x82c + 31*i) != 0;
        for (int i = 8; i < 22; ++i)
            treasures += s->state[0xcff + 29*i] == 2;
        printf("World turn %d: %d rich sites, %d placed items.\n",w2d_savedWord(s->state + 0x135),rich,treasures);
        for (int i = 0; i < w2d_savedWord(s->state + 0x157b); ++i) {
            uint8_t *c = s->state + 0x157d + 65*i;
            if (c[21] > 7) continue;
            printf("Side %d  %.16s  defence %d",c[21],(char *)c+4,c[20]);
            for (int j = 0; j < 4 && (int8_t)c[22+j] >= 0; ++j)
                printf("  unit %d (%d turn%s)",c[22+j],c[26+j],c[26+j] == 1 ? "" : "s");
            putchar('\n');
        }
    }
    if (ok) {
        W2DScenarioPosition *position = (W2DScenarioPosition *)calloc(1,sizeof(*position));
        if (!position || !w2d_readScenarioRoutes(install,s,position->routes)) {
            fputs("Unable to read this scenario's AI.DAT route table.\n", stderr);
            ok = 0;
        } else if (!w2d_completeScenarioWorld(s,armies,position,&seed)) {
            fputs("The scenario requires a garrison or side handoff outside the supported range.\n", stderr);
            ok = 0;
        } else {
            int side = w2d_savedWord(s->state + 0x110), count = 0, owned = 0;
            for (int i = 0; i < w2d_savedWord(s->state + 0x181); ++i) {
                count += armies[i].owner >= 0;
                owned += armies[i].owner == side;
            }
            printf("Starting armies: %d. First side: %d (%.20s), %d %s.\n",
                   count,side,(char *)s->state + 20*side,owned,owned == 1 ? "army" : "armies");
            if (w2d_openScenarioSession(s,armies,position,session)) {
                session->player->tutorial_page = show_tutorial;
                session->player->tutorial_context = (void *)install;
                if (console)
                    printf("Turn %d, side %d, %d gold. Use begin to enter this player's turn.\n",
                           session->turn,side,session->game.gold[side]);
            } else puts("The opening turn requires computer or map processing outside this session.");
        }
        free(position);
    } else puts("The scenario requires a site or item setup outside the supported range.");
    free(armies);
    free(pool);
    return ok;
}

int w2d_newScenario(const char *install, const char *folder, W2DSavedCitySession *session, uint32_t clock_seconds)
{
    static const uint8_t defaults[11] = {0,0,0,0,1,0,15,0,0,1,0};
    static W2DScenario s;
    char line[80];
    char selected[9];
    if (!folder) {
        FILE *catalog = w2d_openScenarioCatalog(install);
        uint8_t record[84];
        if (!catalog) {
            fputs("Cannot open DATA/SCENARIO.ALL in this installation.\n", stderr);
            return 1;
        }
        int index = 0;
        while (fread(record, 1, sizeof(record), catalog) == sizeof(record))
            printf("%d  %.20s\n", index++, (char *)record);
        fputs("Scenario number: ", stdout);
        fflush(stdout);
        char tail[2];
        if (!fgets(line, sizeof(line), stdin) || sscanf(line, "%d %1s", &index, tail) != 1 ||
            !w2d_readScenarioDescriptor(catalog, index, record)) {
            fclose(catalog);
            return 1;
        }
        memcpy(selected, record + 60, 8);
        selected[8] = 0;
        fclose(catalog);
        folder = selected;
    }
    if (!w2d_openScenario(install, folder, &s)) {
        fprintf(stderr, "Unable to load scenario %s and its army set from %s.\n", folder, install);
        return 1;
    }
    printf("%s  |  %d cities  |  %d sites  |  army set %s\n", s.title,
           w2d_savedWord(s.state + 0x157b), w2d_savedWord(s.state + 0x80f), s.army_set);
    if (w2d_savedWord(s.state + 0x12e)) {
        show_tutorial((void *)install,W2D_TUTORIAL_WELCOME);
        int accepted = w2d_acceptScenarioSides(&s, defaults);
        if (accepted) {
            puts("Tutorial setup accepted automatically.");
            accepted = w2d_startWorld(install,&s,session,clock_seconds,1);
        }
        w2d_freeScenario(&s);
        return accepted ? 0 : 1;
    }
    puts("Choose the local players. Commands: sides, human ID, computer ID, off ID, start, quit.");
    for (;;) {
        for (int i = 0; i < 8; ++i) {
            if (!w2d_savedWord(s.state + 0x137 + 2 * i)) continue;
            const char *mode = w2d_savedWord(s.state + 0xc0 + 2 * i) == 3 ? "off" :
                               w2d_savedWord(s.state + 0xd0 + 2 * i) ? "computer" : "human";
            printf("%d  %-20.20s %-8s home (%d,%d), %d gold\n", i, (char *)s.state + 20 * i, mode,
                   w2d_savedWord(s.state + 0x189 + 20 * i), w2d_savedWord(s.state + 0x18b + 20 * i),
                   w2d_savedWord(s.state + 0x185 + 20 * i));
        }
        if (fputs("> ", stdout), fflush(stdout), !fgets(line, sizeof(line), stdin)) break;
        char cmd[12], extra[2];
        int side = -1, fields = sscanf(line, "%11s %d %1s", cmd, &side, extra);
        if (fields < 1 || !strcmp(cmd, "sides")) continue;
        if (!strcmp(cmd, "quit")) break;
        if (!strcmp(cmd, "start")) {
            if (!w2d_acceptScenarioSides(&s, defaults)) {
                puts("Choose at least one active side.");
                continue;
            }
            puts("Scenario and player setup accepted.");
            int ok = w2d_startWorld(install,&s,session,clock_seconds,1);
            w2d_freeScenario(&s);
            return ok ? 0 : 1;
        }
        if (fields == 2 && side >= 0 && side < 8 && w2d_savedWord(s.state + 0x137 + 2 * side) &&
            (!strcmp(cmd, "human") || !strcmp(cmd, "computer") || !strcmp(cmd, "off"))) {
            s.state[0xc0 + 2 * side] = !strcmp(cmd, "off") ? 3 : 2;
            s.state[0xc1 + 2 * side] = 0;
            if (strcmp(cmd, "off")) {
                s.state[0xd0 + 2 * side] = !strcmp(cmd,"computer");
                s.state[0xd1 + 2 * side] = 0;
            }
        } else puts("Use sides, human ID, computer ID, off ID, start or quit.");
    }
    w2d_freeScenario(&s);
    return 0;
}
