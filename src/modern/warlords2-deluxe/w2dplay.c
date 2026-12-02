#include "saved_city.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

int main(int argc, char **argv)
{
    static W2DSavedCitySession s;
    int at_turn_dialog = 0;
    char line[96];
    if (argc < 2 || argc > 3) {
        fputs("Usage: w2dplay local-deluxe.SAV [matching-army-set.DAT]\n", stderr);
        return 2;
    }
    if (!w2d_openSavedCitySession(argv[1], &s)) {
        fputs("Unable to read the Deluxe local-save city and army records.\n", stderr);
        return 1;
    }
    printf("%.8s  |  saved turn %d  |  side %d  |  %d gold\n", s.scenario, s.turn, s.world.side,
           s.game.gold[s.world.side]);
    if (argc == 3 && !w2d_loadArmySet(&s, argv[2])) {
        fputs("Unable to prepare army movement with this save and army set.\n", stderr);
        w2d_freeSavedCitySession(&s);
        return 1;
    }
    puts("Commands: cities, city ID, build SLOT, stop, armies, army ID, move X Y, phase, end, begin, quit.");
    list_cities(&s);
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
        if (at_turn_dialog) {
            if (!strcmp(command, "begin")) {
                if (w2d_beginSavedTurn(&s)) {
                    at_turn_dialog = 0;
                    printf("Side %d is ready for orders.\n",s.world.side);
                } else puts("This turn requires an additional hero, victory or recruitment decision.");
            } else puts("Use begin to enter this player's turn, or quit.");
            continue;
        }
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
            int result = w2d_moveSavedArmy(&s, (int16_t)arg, (int16_t)y);
            if (result < 0) puts("Select an army first.");
            else {
                W2DArmy *army = s.map.selected;
                printf("Army %d at (%d,%d), movement %d. ", (int)(army - s.map.armies),
                       army->position.x, army->position.y, army->movement);
                switch (result) {
                    case 0: puts("Order processed."); break;
                    case 1: puts("No route."); break;
                    case 2: puts("Movement exhausted."); break;
                    case 3: puts("Enemy army encountered. Combat awaits resolution."); break;
                    case 5: puts("Enemy city encountered. Assault awaits resolution."); break;
                    default: puts("Route ended."); break;
                }
            }
        }
        else if (!strcmp(command, "city") && n == 2 && arg >= 0 && arg < s.game.city_count) {
            if (w2d_selectSavedCity(&s, (int16_t)arg))
                city_info(&s);
            else
                puts("This city belongs to another side.");
        } else if (!strcmp(command, "build") && n == 2 && arg >= 1 && arg <= 4 &&
                   s.world.panel.city >= 0) {
            w2d_cityProductionInput(&s.production, 11, (int16_t)(5 + arg), 1);
            city_info(&s);
        } else if (!strcmp(command, "stop") && s.world.panel.city >= 0) {
            w2d_cityProductionInput(&s.production, 9, 9, 0);
            city_info(&s);
        } else if (!strcmp(command, "end")) {
            if (w2d_endSavedTurn(&s)) {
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
            puts("Use cities, city ID, build SLOT, stop, armies, army ID, move X Y, phase, end or quit.");
    }
    w2d_freeSavedCitySession(&s);
    return 0;
}
