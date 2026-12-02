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
    char line[96];
    if (argc != 2) {
        fputs("Usage: w2dplay local-deluxe.SAV\n", stderr);
        return 2;
    }
    if (!w2d_openSavedCitySession(argv[1], &s)) {
        fputs("Unable to read the Deluxe local-save city and army records.\n", stderr);
        return 1;
    }
    printf("%.8s  |  saved turn %d  |  side %d  |  %d gold\n", s.scenario, s.turn, s.world.side,
           s.game.gold[s.world.side]);
    puts("City production session. Commands: cities, city ID, build SLOT, stop, armies, phase, quit.");
    list_cities(&s);
    while (fputs("> ", stdout), fflush(stdout), fgets(line, sizeof(line), stdin)) {
        char command[12], tail[2];
        int arg = 0;
        int n = sscanf(line, "%11s %d %1s", command, &arg, tail);
        if (n < 1)
            continue;
        for (char *t = command; *t; ++t)
            *t = (char)tolower((unsigned char)*t);
        if (!strcmp(command, "quit"))
            break;
        if (!strcmp(command, "cities"))
            list_cities(&s);
        else if (!strcmp(command, "armies"))
            list_armies(&s);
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
        } else if (!strcmp(command, "phase")) {
            int16_t recruits = w2d_runLocalCityProduction(&s.production, s.turn);
            if (recruits < 0)
                puts("This saved position requires vector, computer-player or full-roster processing.");
            else
                printf("City production processed. Recruited armies: %d.\n", recruits);
        } else
            puts("Use cities, city ID, build SLOT, stop, armies, phase or quit.");
    }
    w2d_freeSavedCitySession(&s);
    return 0;
}
