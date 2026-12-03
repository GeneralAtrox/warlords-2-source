#include "saved_city.h"
#include "saved_player.h"
#include "computer_cities.h"
#include "computer_neutral.h"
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

static void list_cities(const W2DSavedCitySession *s)
{
    for (int i = 0; i < s->game.city_count; ++i) {
        const uint8_t *c = s->game.cities[i].bytes;
        if (c[21] != s->world.side)
            continue;
        printf("%d  %-16.16s  ", i, (const char *)c + 4);
        if ((int8_t)c[45] > 0)
            printf("unit %d, %d production phases left\n", (int8_t)c[44], (int8_t)c[45]);
        else
            puts("idle");
    }
}

static void city_info(const W2DSavedCitySession *s)
{
    int i = s->world.panel.city;
    if (i < 0) {
        puts("Select a city first.");
        return;
    }
    const uint8_t *c = s->game.cities[i].bytes;
    printf("%d  %.16s\n", i, (const char *)c + 4);
    for (int j = 0; j < 4; ++j)
        if ((int8_t)c[22 + j] >= 0)
            printf("  slot %d  unit %d  %d phase%s%s\n", j + 1, (int8_t)c[22 + j], (int8_t)c[26 + j],
                   c[26 + j] == 1 ? "" : "s",
                   (int8_t)c[44] == (int8_t)c[22 + j] && (int8_t)c[45] > 0 ? " (producing)" : "");
}

static void list_armies(const W2DSavedCitySession *s)
{
    for (int i = 0; i < s->map.army_count; ++i) {
        const W2DArmy *a = &s->map.armies[i];
        if (a->owner == s->world.side)
            printf("%d  unit %d  (%d,%d)  movement %d  strength %d\n", i, a->type, a->position.x,
                   a->position.y, a->movement, (int8_t)a->bytes8to11[0]);
    }
}

static void run_neutral_army_orders(W2DSavedCitySession *s)
{
    W2DNeutralOrder order;
    int dispatch=w2d_beginNeutralCityOrder(s,&order);
    if (!dispatch) {
        puts("Computer turn reached neutral-city garrison selection.");
        return;
    }
    if (dispatch==1) {
        const W2DArmy *unit=s->map.armies+order.army;
        printf("Army %d ordered to %.16s. At (%d,%d) with %d movement.\n",order.army,
               (const char *)s->game.cities[order.target].bytes+4,unit->position.x,unit->position.y,unit->movement);
        while (s->player->turn_dialog==W2D_COMPUTER_NEUTRAL_BATTLE) {
            int target=order.target;
            int result=w2d_fightNeutralCity(s,&order);
            if (result<0) {
                puts("Computer turn reached an unresolved city encounter.");
                return;
            }
            printf("Army %d %s %.16s.\n",order.army,result ? "captured" : "was defeated at",
                   (const char *)s->game.cities[target].bytes+4);
            if (!w2d_continueNeutralOrder(s,&order)) return;
            if (order.target!=target)
                printf("Army %d ordered onward to %.16s.\n",order.army,(const char *)s->game.cities[order.target].bytes+4);
        }
        if (!w2d_finishNeutralCityOrders(s,&order)) {
            puts("Computer turn reached the next neutral-city order.");
            return;
        }
        if (unit->owner==s->world.side)
            printf("Army %d at (%d,%d) with %d movement after neutral-city orders.\n",
                   order.army,unit->position.x,unit->position.y,unit->movement);
    }
    if (!w2d_processComputerProduction(s)) {
        puts("Computer turn reached its remaining army and production decisions.");
        return;
    }
    for (int i=s->game.city_count; i-- > 0;) {
        const uint8_t *city=s->game.cities[i].bytes;
        if (city[21]==s->world.side && city[45])
            printf("%.16s is training unit %d (%d turn%s remaining).\n",
                   (const char *)city+4,(int8_t)city[44],city[45],city[45]==1 ? "" : "s");
    }
}

static void run_computer_opening(W2DSavedCitySession *s, const char *install)
{
    if (!w2d_beginComputerOpening(s,install)) {
        puts(s->turn==1 ? "Computer turn is waiting for its starting hero data." :
                         "Computer turn reached a hero or production decision.");
        return;
    }
    printf("Turn %d, computer side %d, %d gold.\n",s->turn,s->world.side,s->game.gold[s->world.side]);
    if (!w2d_prepareComputerHeroOrder(s)) puts("Computer turn reached strategic army planning.");
    else if (!w2d_orderComputerHeroToSite(s)) puts("Computer turn reached hero target selection.");
    else {
        W2DSavedPlayer *p=s->player;
        if (p->turn_dialog==W2D_COMPUTER_SITE_ARRIVAL) w2d_finishComputerSiteArrival(s);
        int hero=p->computer_heroes.army[0], site=p->computer_heroes.site;
        W2DArmy *a=s->map.armies+hero;
        if (site>=0)
            printf("Computer hero %d ordered to %.20s. Now at (%d,%d), movement %d.\n",
                   hero,(const char *)p->state+0x815+31*site,a->position.x,a->position.y,a->movement);
        else {
            int target=a->bytes14to17[1]>>1;
            int mission=a->bytes14to17[0]&15;
            const char *destination=NULL;
            if (mission==1 && target<s->game.city_count)
                destination=(const char *)s->game.cities[target].bytes+4;
            else if (target<s->map.ruin_count)
                destination=(const char *)p->state+0x815+31*target;
            if (destination)
                printf("Computer hero %d continued toward %.20s. Now at (%d,%d), movement %d.\n",hero,
                       destination,a->position.x,a->position.y,a->movement);
            else printf("Computer hero %d stayed at (%d,%d), movement %d.\n",hero,a->position.x,a->position.y,a->movement);
        }
        if (p->turn_dialog==W2D_COMPUTER_SITE_ARRIVAL) puts("Computer turn reached the site search.");
        if (p->turn_dialog==W2D_COMPUTER_MOVE_RESULT) puts("Computer turn reached an unresolved movement result.");
        if (p->turn_dialog==W2D_COMPUTER_HERO_ORDERED) {
            if (!w2d_processStandingArmyOrders(s)) puts("Computer turn reached standing army orders.");
            else if (w2d_evaluateComputerCities(s)) {
                const uint8_t *plan=p->plans[s->world.side].bytes;
                printf("Computer city counts: %d friendly, %d enemy, %d neutral. Next: neutral city orders.\n",
                       w2d_savedWord(plan+2),w2d_savedWord(plan+4),w2d_savedWord(plan+6));
                run_neutral_army_orders(s);
            } else puts("Computer turn reached city evaluation.");
        }
    }
    list_armies(s);
}

static const char *const conquest_choices[] = {"occupy","pillage","sack","raze"};

static void show_conquest_choices(W2DVictory *victory)
{
    unsigned mask = w2d_victoryLegal(victory);
    fputs("Available choices:",stdout);
    for (int i = 0; i < 4; ++i)
        if (mask & (1u << i)) printf(" %s",conquest_choices[i]);
    putchar('\n');
}

static void show_tutorial(void *context, int page)
{
    if (!w2d_writeTutorialPage((const char *)context,page,stdout))
        fprintf(stderr,"Unable to read tutorial page %d from this installation.\n",page);
}

static int start_world(const char *install, W2DScenario *s, W2DSavedCitySession *session, uint32_t clock_seconds)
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
    if (ok) {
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

static int new_scenario(const char *install, const char *folder, W2DSavedCitySession *session, uint32_t clock_seconds)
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
            accepted = start_world(install,&s,session,clock_seconds);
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
            int ok = start_world(install,&s,session,clock_seconds);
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

int main(int argc, char **argv)
{
    static W2DSavedCitySession s;
    int at_turn_dialog = 0;
    char line[96];
    const char *install = NULL;
    if ((argc == 3 || argc == 4) && !strcmp(argv[1], "--new")) {
        install = argv[2];
        uint32_t clock_seconds = (uint32_t)time(NULL);
        const char *replay = getenv("W2D_RUNTIME_SEED");
        if (replay) {
            char *tail;
            unsigned long value = strtoul(replay,&tail,10);
            if (!*replay || *tail || value > 65535ul) {
                fputs("W2D_RUNTIME_SEED must be an integer from 0 to 65535.\n",stderr);
                return 2;
            }
            clock_seconds = (uint32_t)value;
        }
        int result = new_scenario(install, argc == 4 ? argv[3] : NULL, &s, clock_seconds);
        if (result || !s.player) return result;
        at_turn_dialog = 1;
    } else if (argc < 2 || argc > 3 || !strcmp(argv[1], "--new")) {
        fputs("Usage: w2dplay local-deluxe.SAV [matching-army-set.DAT]\n"
              "       w2dplay --new installation-folder [scenario-folder-name]\n", stderr);
        return 2;
    } else if (!w2d_openSavedCitySession(argv[1], &s)) {
        fputs("Unable to read the Deluxe local-save city and army records.\n", stderr);
        return 1;
    }
    if (!install) printf("%.8s  |  saved turn %d  |  side %d  |  %d gold\n", s.scenario, s.turn, s.world.side,
                         s.game.gold[s.world.side]);
    if (!install && argc == 3 && !w2d_loadArmySet(&s, argv[2])) {
        fputs("Unable to prepare army movement with this save and army set.\n", stderr);
        w2d_freeSavedCitySession(&s);
        return 1;
    }
    puts("Commands: cities, city ID, build SLOT, stop, armies, army ID, move X Y, attack X Y, phase, end, begin, quit.");
#ifdef _WIN32
    puts("Use map to open the graphical board. For a saved game use map followed by the installation folder.");
#endif
    if (!at_turn_dialog) list_cities(&s);
    while (fputs("> ", stdout), fflush(stdout), fgets(line, sizeof(line), stdin)) {
        char command[12], tail[2];
        int arg = 0, y = 0;
        int n = sscanf(line, "%11s %d %d %1s", command, &arg, &y, tail);
        if (n < 1)
            continue;
        for (char *t = command; *t; ++t)
            *t = (char)tolower((unsigned char)*t);
        if (!strcmp(command, "quit"))
            break;
        if (s.player && s.player->turn_dialog >= W2D_COMPUTER_OPENING) {
            if (!strcmp(command,"armies")) list_armies(&s);
            else if (!strcmp(command,"cities")) list_cities(&s);
            else if (s.player->turn_dialog == W2D_COMPUTER_OPENING && !strcmp(command,"begin")) {
                run_computer_opening(&s,install);
            } else puts("Computer-controlled side. Use armies, cities or quit.");
            continue;
        }
        if (s.world.active) {
            int choice = 0;
            while (choice < 4 && strcmp(command,conquest_choices[choice])) ++choice;
            if (choice == 4 || !w2d_finishLocalConquest(&s,(W2DConquestChoice)(choice+1))) {
                show_conquest_choices(&s.world);
                continue;
            }
            if (!choice) {
                at_turn_dialog = 3;
                city_info(&s);
                puts("Use build SLOT, stop or done to close the city.");
            } else puts("Conquest order processed.");
            continue;
        }
        if (at_turn_dialog == 3) {
            if (!strcmp(command,"done")) {
                at_turn_dialog = 0;
                w2d_tutorialPage(&s,W2D_TUTORIAL_SELECT,4);
                printf("Side %d is ready for orders.\n",s.world.side);
                continue;
            }
            if (strcmp(command,"build") && strcmp(command,"stop")) {
                puts("Use build SLOT, stop or done to close the city.");
                continue;
            }
        }
        if (at_turn_dialog == 1 || at_turn_dialog == 2) {
            if (at_turn_dialog == 2) {
                if (!strcmp(command,"name")) {
                    char *name = line + strspn(line," \t");
                    name += strcspn(name," \t\r\n");
                    name += strspn(name," \t");
                    name[strcspn(name,"\r\n")] = 0;
                    if (*name && w2d_setOfferedHeroName(&s,name)) printf("Offered hero: %s.\n",name);
                    else puts("Enter a name of 1 to 19 characters.");
                } else if (!strcmp(command,"accept") || !strcmp(command,"decline")) {
                    if (s.turn>1) {
                        if (w2d_answerLaterHero(&s,!strcmp(command,"accept"))) {
                            at_turn_dialog=0;
                            printf("Side %d is ready for orders.\n",s.world.side);
                        } else puts("Unable to complete the hero offer and start this turn.");
                    } else if (w2d_answerStartingHero(&s,!strcmp(command,"accept"))) {
                        at_turn_dialog = 3;
                        city_info(&s);
                        puts("Use build SLOT, stop or done to close the city.");
                    } else puts("This hero requires a placement outside the supported starting city.");
                } else puts("Use name NAME, accept, decline or quit.");
            } else if (!strcmp(command,"begin") && s.turn == 1 && install) {
                if (w2d_offerInstalledStartingHero(&s,install)) {
                    at_turn_dialog = 2;
                    printf("%s offers to join you at %.16s. Use name NAME, accept or decline.\n",
                           s.player->hero_name,(char *)s.game.cities[s.player->hero_city].bytes + 4);
                } else puts("Unable to prepare the opening hero offer for this side.");
            } else if (!strcmp(command, "begin")) {
                int result=w2d_beginInstalledSavedTurn(&s,install);
                if (result==2) {
                    at_turn_dialog=2;
                    printf("%s offers to join you at %.16s for %d gold. Use name NAME, accept or decline.\n",
                           s.player->hero_name,(char *)s.game.cities[s.player->hero_city].bytes+4,
                           s.player->hero_offer_price);
                } else if (result==1) {
                    at_turn_dialog = 0;
                    printf("Side %d is ready for orders.\n",s.world.side);
                } else puts("This turn requires an additional hero, victory or recruitment decision.");
            } else puts("Use begin to enter this player's turn, or quit.");
            continue;
        }
#ifdef _WIN32
        if (!strcmp(command, "map")) {
            char *path = line + strspn(line, " \t");
            path += strcspn(path, " \t\r\n");
            path += strspn(path, " \t");
            path[strcspn(path, "\r\n")] = 0;
            const char *root = *path ? path : install;
            if (!root) puts("Enter map followed by the Deluxe installation folder.");
            else {
                puts("Left-click an army to select it, right-click to move, use arrows to pan and Esc to return.");
                fflush(stdout);
                if (!w2d_showMapWindow(&s, root, !install && argc == 3 ? argv[2] : NULL))
                    puts("Unable to open the map with this position and the installed Deluxe graphics.");
            }
            continue;
        }
#endif
        if (!strcmp(command, "cities"))
            list_cities(&s);
        else if (!strcmp(command, "armies"))
            list_armies(&s);
        else if (!strcmp(command, "army") && n == 2 && arg >= 0 && arg < s.map.army_count) {
            if (w2d_selectSavedArmy(&s, (int16_t)arg))
                printf("Army %d selected at (%d,%d).\n", (int)(s.map.selected - s.map.armies),
                       s.map.selected->position.x, s.map.selected->position.y);
            else
                puts("Select an army of the current player and supply the scenario's army-set DAT at startup.");
        } else if (!strcmp(command, "move") && n == 3 && arg >= 0 && arg < 112 && y >= 0 && y < 156) {
            W2DArmy *army = s.map.selected;
            int result = w2d_moveSavedArmy(&s, (int16_t)arg, (int16_t)y);
            if (result < 0) puts("Select an army first.");
            else {
                printf("Army %d at (%d,%d), movement %d. ", (int)(army - s.map.armies),
                       army->position.x, army->position.y, army->movement);
                switch (result) {
                    case 0: puts("Order processed."); break;
                    case 1: puts("No route."); break;
                    case 2: puts("Movement exhausted."); break;
                    case 3:
                        printf("Enemy army encountered. Use attack %d %d to engage.\n",
                               s.player->orders.encounter.x,s.player->orders.encounter.y);
                        break;
                    case 5:
                        printf("Enemy city encountered. Use attack %d %d to engage.\n",
                               s.player->orders.encounter.x,s.player->orders.encounter.y);
                        break;
                    default: puts("Route ended."); break;
                }
            }
        } else if (!strcmp(command,"attack") && n == 3 && arg >= 0 && arg < 112 && y >= 0 && y < 156) {
            int result = w2d_attackSelectedSquare(&s,(int16_t)arg,(int16_t)y);
            if (result < 0) puts("This army cannot resolve that attack.");
            else if (!result) puts("The defending army won the battle.");
            else if (s.world.active) {
                printf("Captured %.16s. ",(char *)s.game.cities[s.world.city].bytes+4);
                show_conquest_choices(&s.world);
            } else puts("The attacking army won the battle.");
        }
        else if (!strcmp(command, "city") && n == 2 && arg >= 0 && arg < s.game.city_count) {
            if (w2d_selectSavedCity(&s, (int16_t)arg)) {
                city_info(&s);
                if (s.player && w2d_savedWord(s.player->state + 0x12e)) at_turn_dialog = 3;
            } else
                puts("This city belongs to another side.");
        } else if (!strcmp(command, "build") && n == 2 && arg >= 1 && arg <= 4 &&
                   s.world.panel.city >= 0) {
            w2d_cityProductionInput(&s.production, 11, (int16_t)(5 + arg), 1);
            city_info(&s);
        } else if (!strcmp(command, "stop") && s.world.panel.city >= 0) {
            w2d_cityProductionInput(&s.production, 9, 9, 0);
            city_info(&s);
        } else if (!strcmp(command, "end")) {
            if (s.player && w2d_savedWord(s.player->state+0x15b)) {
                puts("The game has ended.");
                continue;
            }
            if (install ? w2d_endScenarioTurn(&s) : w2d_endSavedTurn(&s)) {
                if (s.player->turn_dialog == W2D_COMPUTER_OPENING) {
                    run_computer_opening(&s,install);
                    if (s.player->turn_dialog!=W2D_COMPUTER_POST_PRODUCTION) continue;
                    if (!w2d_endScenarioTurn(&s)) {
                        puts("Computer turn reached an unresolved handoff.");
                        continue;
                    }
                }
                if (w2d_savedWord(s.player->state+0x15b))
                    printf("Side %d has won the game.\n",s.world.side);
                printf("Turn %d, side %d, %d gold. Reached the next player's start-of-turn dialog.\n",
                       s.turn, s.world.side, s.game.gold[s.world.side]);
                at_turn_dialog = 1;
            } else puts("This position requires turn processing outside the supported local human handoff.");
        } else if (!strcmp(command, "phase")) {
            int16_t recruits = w2d_runLocalCityProduction(&s.production, s.turn);
            if (recruits < 0)
                puts("This saved position requires vector, computer-player or full-roster processing.");
            else
                printf("City production processed. Recruited armies: %d.\n", recruits);
        } else
            puts("Use cities, city ID, build SLOT, stop, armies, army ID, move X Y, attack X Y, phase, end or quit.");
    }
    w2d_freeSavedCitySession(&s);
    return 0;
}
