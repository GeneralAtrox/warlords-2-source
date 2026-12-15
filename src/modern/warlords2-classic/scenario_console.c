/* W2START's typed commands on the connected world (moved from
 * scenario_start.c unchanged). */
#include "scenario_console.h"
#include "game_world.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static W2cGame *const g = &w2c_game;

static void show_armies(void)
{
    for (int i = 0; i < g->world.army_count; ++i) {
        const W2cSelectedArmy *a = &g->armies[i];
        if (a->owner == g->rules.current_side && w2c_gameInMap(a->position, 0)) {
            uint8_t row[W2C_TYPE_BYTES];
            w2c_armytypeLookup(g->types, a->type, row);
            printf("Army %d: %.*s at %d,%d with %d movement points.\n", i, 20, (char *)(row + 2),
                   a->position.x, a->position.y, a->movement_points);
        }
    }
}

void w2c_consoleShowBattle(void)
{
    if (g->combat.last_city < 0) {
        printf("Army %d %s the field battle at %d,%d. Attacker losses %d, defender losses %d.\n",
               g->combat.last_army, g->combat.attacker_won ? "won" : "lost", g->combat.contact.x, g->combat.contact.y,
               g->combat.attacker_losses, g->combat.defender_losses);
        return;
    }
    printf("Army %d %s %.16s at %d,%d. Attacker losses %d, defender losses %d.\n",
           g->combat.last_army, g->combat.attacker_won ? "captured" : "was defeated at",
           (char *)(g->scenario + 0x157d + 65 * g->combat.last_city + 4), g->combat.contact.x, g->combat.contact.y,
           g->combat.attacker_losses, g->combat.defender_losses);
}

void w2c_consoleLoop(void)
{
    char line[128];
    puts("Commands: armies, cities, move ARMY X Y, step ARMY DIRECTION, select ARMY, portraits, join, split, toggle ARMY, portrait ARMY, route X Y, defend ARMY, skip, next, moveall, inventory HERO, "
         "drop HERO ITEM, take HERO ITEM, plant HERO, build CITY SLOT, end, quit.");
    for (;;) {
        if (g->computer.encounter_result) {
            int id = g->computer.encounter_army;
            printf("Round %u, side %d: army %d reached %d,%d with %d movement points. ",
                   (unsigned)g->turn.round, g->rules.current_side, id, g->armies[id].position.x,
                   g->armies[id].position.y, g->armies[id].movement_points);
            printf("%s battle at %d,%d awaits resolution.\n",
                   g->computer.encounter_result == 5 ? "City" : "Field",
                   g->computer.encounter_target.x, g->computer.encounter_target.y);
            return;
        }
        if (g->combat.capture_pending) {
            fputs("Choose occupy", stdout);
            int16_t pillage = w2c_cityPillageValue(&g->turn, g->combat.last_city);
            int16_t sack = w2c_citySackValue(&g->turn, g->combat.last_city);
            if (pillage)
                printf(", pillage (%d gold)", pillage);
            if (sack)
                printf(", sack (%d gold)", sack);
            if (g->combat.allow_raze)
                fputs(", raze", stdout);
            fputs("> ", stdout);
        } else
            printf("Round %u, side %d, gold %d> ", (unsigned)g->turn.round, g->rules.current_side,
                   g->turn.gold[g->rules.current_side]);
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            puts("");
            break;
        }
        line[strcspn(line, "\r\n")] = 0;
        if (!strcmp(line, "quit"))
            break;
        if (g->combat.capture_pending) {
            static const char *const choices[] = {"occupy", "pillage", "sack", "raze"};
            int i = 0;
            while (i < 4 && strcmp(line, choices[i]))
                ++i;
            if (i == 4 || !w2c_finishConquest(&g->turn, g->combat.last_city, (W2cConquest)i)) {
                puts("Choose an available city action.");
                continue;
            }
            printf("City %d: %s. Treasury %d.\n", g->combat.last_city, choices[i], g->turn.gold[g->rules.current_side]);
            continue;
        }
        if (!strcmp(line, "armies")) {
            show_armies();
            continue;
        }
        if (!strcmp(line, "end")) {
            w2c_endTurn(&g->turn);
            continue;
        }
        int index, x, y;
        char tail;
        if (sscanf(line, "inventory %d %c", &index, &tail) == 1) {
            if (index < 0 || index >= g->world.army_count || g->armies[index].type != 28 ||
                g->armies[index].owner != g->rules.current_side || !w2c_gameInMap(g->armies[index].position, 0)) {
                puts("Choose an active hero.");
                continue;
            }
            int battle = w2c_heroBattleItems(&g->turn, index);
            int command = w2c_heroCommandItems(&g->turn, index);
            int flight = w2c_heroFlightItems(&g->turn, (int16_t)index);
            printf("Hero %d: item bonuses battle %d, command %d, flight items %d.\n",
                   index, battle, command, flight);
            w2c_listHeroInventory(&g->turn, index, 1);
            for (int j = 0; j < g->turn.economy.carried_count; ++j) {
                int item = g->turn.economy.carried[j];
                printf("Item %d: %.20s (%s).\n", item, g->items[item].name,
                       g->items[item].location == 3 ? "carried" : "on ground");
            }
            continue;
        }
        if (sscanf(line, "drop %d %d %c", &index, &x, &tail) == 2 ||
            sscanf(line, "take %d %d %c", &index, &x, &tail) == 2) {
            int take = line[0] == 't';
            int changed = take ? w2c_pickUpHeroItem(&g->turn, index, x) : w2c_dropHeroItem(&g->turn, index, x);
            if (changed)
                printf("Hero %d %s item %d.\n", index, take ? "picked up" : "dropped", x);
            else
                puts("That item is unavailable to this hero.");
            continue;
        }
        if (sscanf(line, "plant %d %c", &index, &tail) == 1) {
            if (w2c_plantStandard(&g->turn, index))
                printf("Hero %d planted standard %d at %d,%d.\n", index, g->rules.current_side,
                       g->armies[index].position.x, g->armies[index].position.y);
            else
                puts("The hero cannot plant their standard here.");
            continue;
        }
        int toggle = sscanf(line, "toggle %d %c", &index, &tail) == 1;
        int portrait = sscanf(line, "portrait %d %c", &index, &tail) == 1;
        if (!strcmp(line, "join") || !strcmp(line, "split") || !strcmp(line, "portraits") || toggle ||
            portrait) {
            W2cGroupPanel panel;
            if (!g->selection.leader) {
                puts("Select an army first.");
                continue;
            }
            w2c_openGroupPanel(&g->turn, &panel);
            if (toggle || portrait) {
                int slot = 0;
                while (slot < panel.count && panel.army[slot] - g->armies != index)
                    ++slot;
                if (slot == panel.count) {
                    puts("Choose an army on the selected square.");
                    continue;
                }
                if (toggle)
                    w2c_toggleGroupArmy(&g->turn, &panel, slot);
                else
                    w2c_selectGroupPortrait(&g->turn, &panel, slot);
            } else if (!strcmp(line, "join"))
                w2c_joinTileGroups(&g->turn, &panel);
            else if (!strcmp(line, "split"))
                w2c_splitTileGroups(&g->turn, &panel);
            printf("Selected group of %d led by army %d.\n", g->world.group_count,
                   (int)(g->selection.leader - g->armies));
            if (!strcmp(line, "portraits"))
                for (int i = 0; i < panel.count; ++i)
                    printf("Army %d: group %d%s.\n", (int)(panel.army[i] - g->armies), panel.group[i] + 1,
                           panel.selected[i] ? ", selected" : "");
            continue;
        }
        if (sscanf(line, "route %d %d %c", &x, &y, &tail) == 2) {
            W2cPoint tile;
            if (!g->selection.leader || x < 0 || y < 0 || x >= W2C_MAP_WIDTH || y >= W2C_MAP_HEIGHT) {
                puts("Select an army and choose a square on the map.");
                continue;
            }
            tile.x = (int16_t)x;
            tile.y = (int16_t)y;
            if (!w2c_humanRouteTileVisible(&g->turn, tile)) {
                puts("That square is hidden.");
                continue;
            }
            if (w2c_orderSelectedArmyToTile(&g->selection, tile, 1)) {
                if (g->selection.leader->destination.x < 0)
                    puts("Cleared the group's route.");
                else
                    printf("Assigned the group a route to %d,%d.\n", x, y);
            }
            continue;
        }
        if (!strcmp(line, "moveall")) {
            w2c_moveAssignedGroups(&g->turn);
            puts("Finished assigned moves.");
            continue;
        }
        int select_army = sscanf(line, "select %d %c", &index, &tail) == 1;
        if (select_army || !strcmp(line, "next") || !strcmp(line, "skip")) {
            if (select_army) {
                if (index < 0 || index >= g->world.army_count || g->armies[index].owner != g->rules.current_side ||
                    !w2c_gameInMap(g->armies[index].position, 0)) {
                    puts("Choose an active army.");
                    continue;
                }
                w2c_selectArmyGroup(&g->turn, &g->armies[index]);
            } else if (!strcmp(line, "skip"))
                w2c_skipArmyGroup(&g->turn);
            else
                w2c_selectNextArmy(&g->turn);
            if (g->selection.leader)
                printf("Selected army %d at %d,%d.\n", (int)(g->selection.leader - g->armies),
                       g->selection.leader->position.x, g->selection.leader->position.y);
            else
                puts("No available army.");
            continue;
        }
        if (sscanf(line, "defend %d %c", &index, &tail) == 1) {
            if (index < 0 || index >= g->world.army_count || g->armies[index].owner != g->rules.current_side ||
                !w2c_gameInMap(g->armies[index].position, 0)) {
                puts("Choose an active army.");
                continue;
            }
            if (!w2c_selectArmyGroup(&g->turn, &g->armies[index]))
                continue;
            int count = g->world.group_count;
            w2c_defendSelectedArmies(&g->turn);
            printf("Ordered %d to defend at %d,%d.\n", count, g->armies[index].position.x, g->armies[index].position.y);
            continue;
        }
        char direction[4];
        if (sscanf(line, "step %d %3s %c", &index, direction, &tail) == 2) {
            static const char *const directions[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
            for (char *letter = direction; *letter; ++letter)
                *letter = (char)toupper((unsigned char)*letter);
            int dir = 0;
            while (dir < 8 && strcmp(direction, directions[dir]))
                ++dir;
            if (dir == 8 || index < 0 || index >= g->world.army_count ||
                g->armies[index].owner != g->rules.current_side || !w2c_gameInMap(g->armies[index].position, 0)) {
                puts("Use step ARMY N|NE|E|SE|S|SW|W|NW with an active army.");
                continue;
            }
            if (!w2c_selectArmyGroup(&g->turn, &g->armies[index]))
                continue;
            int members = g->world.group_count;
            unsigned previous = g->combat.battle_number;
            int result = w2c_stepSelectedGroup(&g->turn, (uint8_t)dir);
            printf("Group of %d stepped %s (result %d).\n", members, directions[dir], result);
            if (g->combat.battle_number != previous)
                w2c_consoleShowBattle();
            continue;
        }
        if (sscanf(line, "move %d %d %d %c", &index, &x, &y, &tail) == 3) {
            W2cPoint p;
            p.x = (int16_t)x;
            p.y = (int16_t)y;
            if (index < 0 || index >= g->world.army_count || !w2c_gameInMap(p, 0) || x != p.x || y != p.y ||
                g->armies[index].owner != g->rules.current_side || !w2c_gameInMap(g->armies[index].position, 0)) {
                puts("Invalid army or destination.");
                continue;
            }
            memset(g->selection.armies, 0, sizeof(g->selection.armies));
            g->selection.leader = g->selection.armies[0] = &g->armies[index];
            w2c_stackMovementMode(&g->turn);
            int result = w2c_moveStack(&g->world, p, 1);
            if ((result == 5 && w2c_attackCity(&g->turn)) || (result == 3 && w2c_attackHostileArmy(&g->turn))) {
                w2c_consoleShowBattle();
                continue;
            }
            printf("Army %d now at %d,%d with %d movement points (result %d).\n", index,
                   g->armies[index].position.x, g->armies[index].position.y, g->armies[index].movement_points, result);
            continue;
        }
        if (sscanf(line, "build %d %d %c", &index, &x, &tail) == 2) {
            if (index < 0 || index >= g->rules.city_count || g->cities[index].owner != g->rules.current_side ||
                x < 1 || x > 4 || g->production[index].units[x - 1] < 0) {
                puts("That production order is unavailable.");
                continue;
            }
            int16_t selected = g->production[index].current;
            w2c_selectCityProductionSlot(&g->production[index], (int16_t)(x - 1), &selected);
            printf("City %d queued unit %d.\n", index, g->production[index].current);
            continue;
        }
        if (!strcmp(line, "cities")) {
            for (int i = 0; i < g->rules.city_count; ++i)
                if (g->cities[i].owner == g->rules.current_side)
                    printf("City %d: %.*s at %d,%d, production %d, remaining %d.\n", i, 16,
                           (char *)(g->scenario + 0x157d + 65 * i + 4), g->cities[i].position.x,
                           g->cities[i].position.y, g->production[i].current, g->production[i].remaining);
            continue;
        }
        puts("Use armies, cities, move ARMY X Y, step ARMY DIRECTION, select ARMY, portraits, join, split, toggle ARMY, portrait ARMY, route X Y, defend ARMY, skip, next, moveall, inventory HERO, "
             "drop HERO ITEM, take HERO ITEM, plant HERO, build CITY SLOT, end or quit.");
    }
}
