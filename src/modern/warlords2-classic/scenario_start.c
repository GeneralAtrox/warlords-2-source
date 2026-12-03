/* Console adapter for the recovered Classic city setup and opening human turn. */
#include "startup.h"
#include "random.h"
#include "sites.h"
#include "new_world.h"
#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "hero_inventory.h"
#include "groups.h"
#ifdef _WIN32
#include "board_window.h"
#include <io.h>
#endif
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CELLS = W2C_MAP_WIDTH * W2C_MAP_HEIGHT, MAX_CITIES = 100, MAX_SITES = 40 };
static uint8_t scenario[12001], *overlay, *terrain, types[W2C_UNIT_TYPES * W2C_TYPE_BYTES];
static uint16_t *tiles;
static uint8_t defence[MAX_CITIES], traits[W2C_UNIT_TYPES * 6], diplomacy[80], fly[W2C_UNIT_TYPES];
static W2cCity cities[MAX_CITIES];
static W2cSite sites[MAX_SITES];
static uint8_t site_contents[MAX_SITES], site_guards[MAX_SITES], item_pool[4 + 26 * 50];
static W2cRuinState ruins = {site_contents, site_guards, {0}};
static size_t item_pool_bytes;
static W2cItem items[22];
static W2cCityProduction production[MAX_CITIES];
static W2cSelectedArmy *armies;
static W2cTurn turn;
static W2cArmyWorld world;
static W2cSelection selection;
static W2cMovement movement;
static W2cSearch rules;
static W2cRandom random_state;
static W2cNewWorld new_world;
static W2cComputer computer;
static W2cCombat combat;
static W2cHeroBattleRecords hero_records;
static W2cPathCache cache;
static int16_t *weights;
static int choice = -1, chosen_city = -1;

static uint32_t game_movement_event(W2cArmyWorld *world, W2cMoveEvent event, W2cPoint position)
{
    if (event == W2C_REVEAL_TILE && world->selection->movement->search->computer_turn)
        return (uint32_t)w2c_revealComputerSearchStep(&turn, position);
    return event == W2C_CLOCK ? UINT32_MAX : 0;
}

static int16_t word(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | (uint16_t)p[1] << 8);
}

static W2cPoint point(const uint8_t *p)
{
    W2cPoint result;
    result.x = word(p);
    result.y = word(p + 2);
    return result;
}

static int read_file(const char *path, void *data, size_t length)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Cannot open %s\n", path);
        return 0;
    }
    int ok = fread(data, 1, length, f) == length && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    if (!ok)
        fprintf(stderr, "Incorrect file size for %s\n", path);
    return ok;
}

static int read_scenario_file(const char *prefix, const char *ext, void *data, size_t length)
{
    char path[512];
    if (strlen(prefix) + strlen(ext) >= sizeof(path)) {
        fputs("Scenario path too long\n", stderr);
        return 0;
    }
    strcpy(path, prefix);
    strcat(path, ext);
    return read_file(path, data, length);
}

static int read_item_file(const char *prefix)
{
    char path[512];
    if (strlen(prefix) + 4 >= sizeof(path))
        return 0;
    strcpy(path, prefix);
    strcat(path, ".ITM");
    FILE *f = fopen(path, "rb");
    if (!f)
        return errno == ENOENT;
    item_pool_bytes = fread(item_pool, 1, sizeof(item_pool), f);
    int ok = item_pool_bytes > 0 && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    if (!ok)
        fprintf(stderr, "Invalid Classic item file: %s\n", path);
    return ok;
}

static int in_map(W2cPoint p, int margin)
{
    return p.x >= 0 && p.y >= 0 && p.x < W2C_MAP_WIDTH - margin && p.y < W2C_MAP_HEIGHT - margin;
}

static int16_t roll(void *context, int16_t faces, int16_t adjustment)
{
    (void)context;
    return w2c_dice(&random_state, 1, faces, adjustment);
}

static void order_notice(W2cSelection *unused, W2cOrderEvent notice)
{
    (void)unused;
    if (notice == W2C_ORDER_REJECTED)
        puts("No route.");
}

static void show_battle(void);

static int16_t service(W2cTurn *t, W2cTurnEvent event, int16_t arg)
{
    if (event == W2C_SHOW_ARMIES_SUNK)
        printf("%d %s sank.\n", arg, arg == 1 ? "army" : "armies");
    if (event == W2C_SHOW_COMPUTER_BATTLE)
        show_battle();
    if (event == W2C_ROLL_DIPLOMACY)
        return roll(NULL, arg, 0);
    if (event == W2C_ROLL_SIDE)
        return roll(NULL, arg, -1);
    if (event == W2C_ROLL_RECRUIT_OFFSET)
        return roll(NULL, arg, -2);
    if (event == W2C_OPEN_HOME_PRODUCTION) {
        int side = rules.current_side, city = w2c_getCityAt(t, t->home[side]);
        if (city < 0 || cities[city].owner != side)
            return 0;
        printf("Round %u, side %d, home %.*s, treasury %d\n", (unsigned)t->round, side, 16,
               (char *)(scenario + 0x157d + 65 * city + 4), t->gold[side]);
        uint8_t row[W2C_TYPE_BYTES];
        for (int j = 0; j < 4 && production[city].units[j] >= 0; ++j) {
            w2c_armytypeLookup(types, production[city].units[j], row);
            printf("  Slot %d: %.*s, %d turn%s, strength %d, movement %d\n", j + 1, 20, (char *)(row + 2),
                   production[city].time[j], production[city].time[j] == 1 ? "" : "s",
                   production[city].strength[j], production[city].movement[j]);
        }
        if (choice >= 0 && production[city].units[choice] >= 0) {
            int16_t selected = production[city].current;
            w2c_selectCityProductionSlot(&production[city], (int16_t)choice, &selected);
            chosen_city = city;
            printf("Queued unit %d in slot %d; %d turn%s remaining.\n", production[city].current, choice + 1,
                   production[city].remaining, production[city].remaining == 1 ? "" : "s");
        }
    }
    return 0;
}

static size_t directory_length(const char *path, size_t end)
{
    while (end && path[end - 1] != '/' && path[end - 1] != '\\')
        --end;
    return end;
}

static int saved_opponent_records;

static void connect_combat(void)
{
    turn.computer = &computer;
    computer.combat = &combat;
    combat.cities = cities;
    w2c_readHeroBattleRecords(&hero_records, scenario);
    combat.heroes = &hero_records;
    combat.strength_bonus_limit = word(scenario + 0x112);
    combat.alternate_dice = word(scenario + 0x126);
    combat.allow_raze = rules.edition != W2C_CLASSIC_111 || word(scenario + 0x114);
    for (int owner = 0; owner < 8; ++owner)
        for (int opponent = 0; opponent < 8; ++opponent)
            for (int kind = 0; kind < 5; ++kind)
                combat.losses[owner][opponent][kind] =
                    word(scenario + 0x1163 + 2 * (40 * owner + 5 * opponent + kind));
    computer.random = &random_state;
    computer.unit_grades = (int8_t *)(scenario + 0x60b);
    computer.unit_records = types;
    computer.city_defence = defence;
    computer.distribute_cities = word(scenario + 0x128);
    for (int side = 0; side < 8; ++side) {
        computer.personality[side] = word(scenario + 0xc0 + 2 * side);
        computer.quest_active[side] = word(scenario + 0x1103 + 12 * side);
        computer.quest_type[side] = word(scenario + 0x1105 + 12 * side);
        computer.quest_hero[side] = word(scenario + 0x1107 + 12 * side);
        computer.quest_target[side] = word(scenario + 0x1109 + 12 * side);
        computer.quest_goal[side] = word(scenario + 0x110b + 12 * side);
        computer.quest_progress[side] = word(scenario + 0x110d + 12 * side);
    }
    computer.quest_game_ended = word(scenario + 0x15b);
}

static int setup_computers(const char *army_path)
{
    connect_combat();
    if (!w2c_configureSetupSides(&turn, cities))
        return 0;
    size_t dir = directory_length(army_path, strlen(army_path));
    size_t root = dir ? directory_length(army_path, dir - 1) : 0;
    for (int side = 0; side < 8; ++side) {
        if (!turn.active[side] || turn.levels[side] != 1)
            continue;
        int index = word(scenario + 0xe0 + 2 * side);
        int kind = computer.personality[side];
        char path[512];
        if (index < 0 || index > 999 || kind < 0 || kind > 2 || root + 16 >= sizeof(path))
            return 0;
        memcpy(path, army_path, root);
        sprintf(path + root, "CARDS/%c%03d.CRD", "KLW"[kind], index);
        if (!read_file(path, computer.card[side], W2C_CARD_BYTES))
            return 0;
        int plans = word(computer.card[side] + 8);
        if (plans < 0 || plans > 4)
            return 0;
    }
    w2c_initComputerPlayers(&turn);
    return 1;
}

static int connect_scenario(int later, int validate_homes, int saved, const char *army_path)
{
    static const int16_t costs[12] = {1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2};
    if (!saved)
        w2c_prepareScenarioData(scenario);
    rules.city_count = word(scenario + 0x157b);
    world.site_count = word(scenario + 0x80f);
    if (rules.city_count < 1 || rules.city_count > MAX_CITIES || world.site_count < 0 ||
        world.site_count > MAX_SITES)
        return 0;
    for (unsigned i = 0; i < (unsigned)CELLS; ++i) {
        uint8_t *bytes = (uint8_t *)&tiles[i];
        tiles[i] = (uint16_t)word(bytes);
        if (scenario[0x710 + (uint8_t)tiles[i]] >= 12)
            return 0;
    }
    for (int i = 0; i < 29; ++i) {
        int id = word(types + i * 62);
        if (id < 0 || id >= 29)
            return 0;
        for (int j = 0; j < i; ++j)
            if (word(types + j * 62) == id)
                return 0;
    }
    for (int i = 0; i < rules.city_count; ++i) {
        const uint8_t *row = scenario + 0x157d + 65 * i;
        W2cCityProduction *q = &production[i];
        cities[i].position = point(row);
        cities[i].owner = row[21];
        new_world.region[i] = row[47];
        if (!in_map(cities[i].position, 1) || (cities[i].owner > 7 && cities[i].owner != 15))
            return 0;
        defence[i] = row[20];
        memcpy(q->units, row + 22, 4);
        memcpy(q->time, row + 26, 4);
        memcpy(q->strength, row + 30, 4);
        memcpy(q->movement, row + 34, 4);
        memcpy(q->cost, row + 38, 4);
        for (int slot = 0; slot < 4; ++slot)
            if (q->units[slot] < -1 || q->units[slot] >= 29)
                return 0;
        q->income = word(row + 42);
        q->current = (int8_t)row[44];
        q->remaining = (int8_t)row[45];
        q->active = (int8_t)row[48];
        q->vectoring = word(row + 49);
        q->vector_target = point(row + 51);
    }
    for (int i = 0; i < world.site_count; ++i) {
        const uint8_t *row = scenario + 0x811 + 31 * i;
        sites[i].position = point(row);
        if (!in_map(sites[i].position, 0))
            return 0;
        sites[i].type = row[24];
        site_contents[i] = row[25];
        site_guards[i] = row[26];
        sites[i].rich = (uint16_t)word(row + 27);
        sites[i].revealed_to = (uint16_t)word(row + 29);
    }
    for (int i = 0; i < 22; ++i) {
        const uint8_t *row = scenario + 0xce9 + 29 * i;
        memcpy(items[i].name, row, 20);
        items[i].power = (int8_t)row[20];
        items[i].amount = (int8_t)row[21];
        items[i].location = (int8_t)row[22];
        items[i].carrier = word(row + 23);
        W2cPoint p = point(row + 25);
        items[i].x = p.x;
        items[i].y = p.y;
        if (items[i].location == 1 && !in_map(p, 0))
            return 0;
    }
    turn.world = &world;
    turn.world_map = &new_world;
    new_world.overlay = overlay;
    world.selection = &selection;
    world.event = game_movement_event;
    selection.movement = &movement;
    movement.search = &rules;
    world.tiles = tiles;
    world.armies = armies;
    world.army_capacity = 1000;
    world.army_count = 10;
    world.sites = sites;
    turn.ruins = &ruins;
    for (int i = 0; i < 10; ++i)
        ruins.guardian_strength[i] = word(scenario + 0x1007 + 2 * i);
    world.strength = (const int8_t *)(scenario + 0x60b);
    world.diplomacy = diplomacy;
    world.can_fly = fly;
    turn.diplomacy = diplomacy;
    memcpy(diplomacy, scenario + 0x153b, sizeof(diplomacy));
    movement.map.tiles = tiles;
    movement.map.move_cost = costs;
    movement.map.classes = scenario + 0x710;
    movement.terrain = terrain;
    movement.weights = weights;
    movement.cache = &cache;
    selection.notify = order_notice;
    movement.memory_ready = 1;
    rules.edition = later ? W2C_CLASSIC_111 : validate_homes ? W2C_CLASSIC_102A : W2C_CLASSIC_102;
    rules.visibility = overlay;
    rules.cities = cities;
    turn.economy.items = items;
    turn.production = production;
    turn.unit_traits = traits;
    turn.neutral_level = word(scenario + 0x11a);
    if (turn.neutral_level < 0 || turn.neutral_level > 3)
        return 0;
    turn.hide_sites = word(scenario + 0x11e);
    turn.tutorial = word(scenario + 0x12e);
    turn.tutorial_flags = scenario[0x134];
    turn.service = service;
    turn.round = saved ? (uint16_t)word(scenario + 0x135) : 1;
    turn.random_order = word(scenario + 0x122);
    rules.hidden_map = word(scenario + 0x124);
    turn.order_index = word(scenario + 0x173);
    turn.new_round = word(scenario + 0x118);
    for (int i = 0; i < 8; ++i) {
        turn.levels[i] = word(scenario + 0xd0 + 2 * i);
        turn.enhanced[i] = word(scenario + 0xf0 + 2 * i);
        turn.active[i] = word(scenario + 0x137 + 2 * i);
        turn.home[i] = point(scenario + 0x189 + 20 * i);
        turn.capitol[i] = point(scenario + 0x193 + 20 * i);
        turn.diplomacy_score[i] = word(scenario + 0x10e3 + 2 * i);
        turn.order[i] = word(scenario + 0x163 + 2 * i);
        new_world.exposed[i] = word(scenario + 0x147 + 2 * i);
        turn.gold[i] = (saved || turn.active[i]) ? word(scenario + 0x185 + 20 * i) : 0;
    }
    rules.current_side = word(scenario + 0x110);
    if (rules.current_side < 0 || rules.current_side >= 8 || !turn.active[rules.current_side] ||
        turn.levels[rules.current_side] == 1)
        return 0;
    if (saved) {
        int human_only = 1;
        for (int i = 0; i < 8; ++i)
            if (turn.active[i] && turn.levels[i] == 1)
                human_only = 0;
        if (human_only && saved_opponent_records)
            connect_combat();
        new_world.diplomacy_enabled = word(scenario + 0x11c);
        new_world.viewport = point(scenario + 0x17d);
        selection.viewport.x = word(scenario + 0x177);
        selection.viewport.y = word(scenario + 0x175);
        w2c_buildArmyMoveFlags(types, traits);
        for (int i = 0; i < 29; ++i)
            fly[i] = traits[i * 6];
        unsigned seen = 0;
        for (int i = 0; i < 8; ++i) {
            if (turn.order[i] < 0 || turn.order[i] > 7 || (seen & (1U << turn.order[i])))
                return 0;
            seen |= 1U << turn.order[i];
        }
        world.army_count = word(scenario + 0x181);
        if (world.army_count < 0 || world.army_count > 1000 || turn.order_index < 0 || turn.order_index > 8)
            return 0;
        w2c_setTerrain(&movement, rules.current_side, 1);
        turn.displayed_side = rules.current_side;
        return 1;
    }
    if (!setup_computers(army_path))
        return 0;
    w2c_setTurnOrder(&turn);
    w2c_nextSide(&turn);
    W2cStartup start = {&turn, cities, defence, types, 0, roll, NULL};
    start.distribute_cities = word(scenario + 0x128);
    W2cSiteSetup site_setup = {sites, items, site_contents, site_guards, NULL, 0, &random_state};
    site_setup.item_file = item_pool_bytes ? item_pool : NULL;
    site_setup.item_bytes = item_pool_bytes;
    new_world.unit_traits = traits;
    new_world.human_advantage = word(scenario + 0x116);
    new_world.diplomacy_enabled = word(scenario + 0x11c);
    if (!w2c_startNewWorld(&start, &site_setup, &new_world))
        return 0;
    for (int i = 0; i < 29; ++i)
        fly[i] = traits[i * 6];
    return 1;
}

/* The loader embeds two length-prefixed files, or four for custom maps, before
 * the optional strategy data. Human battles need the final 56 opponent words
 * of each 1,068-byte player record. The first 956 bytes belong to AI orders. */
static int w2c_readSavedOpponents(FILE *f)
{
    int chunks = word(scenario + 0x120) ? 4 : 2;
    for (int i = 0; i < chunks; ++i) {
        uint8_t size[4];
        if (fread(size, 1, sizeof(size), f) != sizeof(size))
            return 0;
        uint32_t n = (uint32_t)size[0] | (uint32_t)size[1] << 8 | (uint32_t)size[2] << 16 |
                     (uint32_t)size[3] << 24;
        if (n > 65535 || fseek(f, (long)n, SEEK_CUR))
            return 0;
    }
    for (int player = 0; player < 8; ++player) {
        uint8_t opponents[112];
        if (fseek(f, 956L, SEEK_CUR) || fread(opponents, 1, sizeof(opponents), f) != sizeof(opponents))
            return 0;
        for (int k = 0; k < 7; ++k)
            for (int side = 0; side < 8; ++side)
                computer.player[player].opponent[k][side] = word(opponents + 2 * (8 * k + side));
    }
    return 1;
}

static int read_save(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Cannot open %s\n", path);
        return 0;
    }
    int ok = fseek(f, 84, SEEK_SET) == 0 && fread(scenario, 1, sizeof(scenario), f) == sizeof(scenario) &&
             fread(tiles, sizeof(*tiles), CELLS, f) == CELLS;
    uint8_t row[22];
    for (int i = 0; ok && i < 1000; ++i) {
        if (fread(row, 1, 22, f) != 22) {
            ok = 0;
            break;
        }
        W2cSelectedArmy *a = &armies[i];
        a->position = point(row);
        a->type = row[4];
        a->owner = row[5];
        a->base_movement = (int8_t)row[6];
        a->movement_points = (int8_t)row[7];
        a->strength = (int8_t)row[8];
        a->home_city = (int8_t)row[9];
        a->experience = (int8_t)row[10];
        a->upkeep = (int8_t)row[11];
        a->flags = (uint16_t)word(row + 12);
        a->orders = row[14];
        a->vector = row[15];
        a->arrival = row[16];
        a->reserved = row[17];
        a->destination = point(row + 18);
        if (i < word(scenario + 0x181) && a->owner != 255) {
            if ((a->owner > 7 && a->owner != 15) || a->type >= 29)
                ok = 0;
            if (!in_map(a->position, 0) &&
                !(a->position.y == -1 && (a->position.x == -1 || a->position.x == -2)))
                ok = 0;
        }
    }
    if (ok)
        ok = fread(overlay, 1, CELLS, f) == CELLS && fread(new_world.explored, 1, CELLS, f) == CELLS;
    if (ok)
        saved_opponent_records = w2c_readSavedOpponents(f);
    fclose(f);
    return ok;
}

static void show_armies(void)
{
    for (int i = 0; i < world.army_count; ++i) {
        const W2cSelectedArmy *a = &armies[i];
        if (a->owner == rules.current_side && in_map(a->position, 0)) {
            uint8_t row[W2C_TYPE_BYTES];
            w2c_armytypeLookup(types, a->type, row);
            printf("Army %d: %.*s at %d,%d with %d movement points.\n", i, 20, (char *)(row + 2),
                   a->position.x, a->position.y, a->movement_points);
        }
    }
}

static void show_battle(void)
{
    if (combat.last_city < 0) {
        printf("Army %d %s the field battle at %d,%d. Attacker losses %d, defender losses %d.\n",
               combat.last_army, combat.attacker_won ? "won" : "lost", combat.contact.x, combat.contact.y,
               combat.attacker_losses, combat.defender_losses);
        return;
    }
    printf("Army %d %s %.16s at %d,%d. Attacker losses %d, defender losses %d.\n",
           combat.last_army, combat.attacker_won ? "captured" : "was defeated at",
           (char *)(scenario + 0x157d + 65 * combat.last_city + 4), combat.contact.x, combat.contact.y,
           combat.attacker_losses, combat.defender_losses);
}

static void command_loop(void)
{
    char line[128];
    puts("Commands: armies, cities, move ARMY X Y, step ARMY DIRECTION, select ARMY, portraits, join, split, toggle ARMY, portrait ARMY, route X Y, defend ARMY, skip, next, moveall, inventory HERO, "
         "drop HERO ITEM, take HERO ITEM, plant HERO, build CITY SLOT, end, quit.");
    for (;;) {
        if (computer.encounter_result) {
            int id = computer.encounter_army;
            printf("Round %u, side %d: army %d reached %d,%d with %d movement points. ",
                   (unsigned)turn.round, rules.current_side, id, armies[id].position.x,
                   armies[id].position.y, armies[id].movement_points);
            printf("%s battle at %d,%d awaits resolution.\n",
                   computer.encounter_result == 5 ? "City" : "Field",
                   computer.encounter_target.x, computer.encounter_target.y);
            return;
        }
        if (combat.capture_pending) {
            fputs("Choose occupy", stdout);
            int16_t pillage = w2c_cityPillageValue(&turn, combat.last_city);
            int16_t sack = w2c_citySackValue(&turn, combat.last_city);
            if (pillage)
                printf(", pillage (%d gold)", pillage);
            if (sack)
                printf(", sack (%d gold)", sack);
            if (combat.allow_raze)
                fputs(", raze", stdout);
            fputs("> ", stdout);
        } else
            printf("Round %u, side %d, gold %d> ", (unsigned)turn.round, rules.current_side,
                   turn.gold[rules.current_side]);
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            puts("");
            break;
        }
        line[strcspn(line, "\r\n")] = 0;
        if (!strcmp(line, "quit"))
            break;
        if (combat.capture_pending) {
            static const char *const choices[] = {"occupy", "pillage", "sack", "raze"};
            int i = 0;
            while (i < 4 && strcmp(line, choices[i]))
                ++i;
            if (i == 4 || !w2c_finishConquest(&turn, combat.last_city, (W2cConquest)i)) {
                puts("Choose an available city action.");
                continue;
            }
            printf("City %d: %s. Treasury %d.\n", combat.last_city, choices[i], turn.gold[rules.current_side]);
            continue;
        }
        if (!strcmp(line, "armies")) {
            show_armies();
            continue;
        }
        if (!strcmp(line, "end")) {
            w2c_endTurn(&turn);
            continue;
        }
        int index, x, y;
        char tail;
        if (sscanf(line, "inventory %d %c", &index, &tail) == 1) {
            if (index < 0 || index >= world.army_count || armies[index].type != 28 ||
                armies[index].owner != rules.current_side || !in_map(armies[index].position, 0)) {
                puts("Choose an active hero.");
                continue;
            }
            int battle = w2c_heroBattleItems(&turn, index);
            int command = w2c_heroCommandItems(&turn, index);
            int flight = w2c_heroFlightItems(&turn, (int16_t)index);
            printf("Hero %d: item bonuses battle %d, command %d, flight items %d.\n",
                   index, battle, command, flight);
            w2c_listHeroInventory(&turn, index, 1);
            for (int j = 0; j < turn.economy.carried_count; ++j) {
                int item = turn.economy.carried[j];
                printf("Item %d: %.20s (%s).\n", item, items[item].name,
                       items[item].location == 3 ? "carried" : "on ground");
            }
            continue;
        }
        if (sscanf(line, "drop %d %d %c", &index, &x, &tail) == 2 ||
            sscanf(line, "take %d %d %c", &index, &x, &tail) == 2) {
            int take = line[0] == 't';
            int changed = take ? w2c_pickUpHeroItem(&turn, index, x) : w2c_dropHeroItem(&turn, index, x);
            if (changed)
                printf("Hero %d %s item %d.\n", index, take ? "picked up" : "dropped", x);
            else
                puts("That item is unavailable to this hero.");
            continue;
        }
        if (sscanf(line, "plant %d %c", &index, &tail) == 1) {
            if (w2c_plantStandard(&turn, index))
                printf("Hero %d planted standard %d at %d,%d.\n", index, rules.current_side,
                       armies[index].position.x, armies[index].position.y);
            else
                puts("The hero cannot plant their standard here.");
            continue;
        }
        int toggle = sscanf(line, "toggle %d %c", &index, &tail) == 1;
        int portrait = sscanf(line, "portrait %d %c", &index, &tail) == 1;
        if (!strcmp(line, "join") || !strcmp(line, "split") || !strcmp(line, "portraits") || toggle ||
            portrait) {
            W2cGroupPanel panel;
            if (!selection.leader) {
                puts("Select an army first.");
                continue;
            }
            w2c_openGroupPanel(&turn, &panel);
            if (toggle || portrait) {
                int slot = 0;
                while (slot < panel.count && panel.army[slot] - armies != index)
                    ++slot;
                if (slot == panel.count) {
                    puts("Choose an army on the selected square.");
                    continue;
                }
                if (toggle)
                    w2c_toggleGroupArmy(&turn, &panel, slot);
                else
                    w2c_selectGroupPortrait(&turn, &panel, slot);
            } else if (!strcmp(line, "join"))
                w2c_joinTileGroups(&turn, &panel);
            else if (!strcmp(line, "split"))
                w2c_splitTileGroups(&turn, &panel);
            printf("Selected group of %d led by army %d.\n", world.group_count,
                   (int)(selection.leader - armies));
            if (!strcmp(line, "portraits"))
                for (int i = 0; i < panel.count; ++i)
                    printf("Army %d: group %d%s.\n", (int)(panel.army[i] - armies), panel.group[i] + 1,
                           panel.selected[i] ? ", selected" : "");
            continue;
        }
        if (sscanf(line, "route %d %d %c", &x, &y, &tail) == 2) {
            W2cPoint tile;
            if (!selection.leader || x < 0 || y < 0 || x >= W2C_MAP_WIDTH || y >= W2C_MAP_HEIGHT) {
                puts("Select an army and choose a square on the map.");
                continue;
            }
            tile.x = (int16_t)x;
            tile.y = (int16_t)y;
            if (!w2c_humanRouteTileVisible(&turn, tile)) {
                puts("That square is hidden.");
                continue;
            }
            if (w2c_orderSelectedArmyToTile(&selection, tile, 1)) {
                if (selection.leader->destination.x < 0)
                    puts("Cleared the group's route.");
                else
                    printf("Assigned the group a route to %d,%d.\n", x, y);
            }
            continue;
        }
        if (!strcmp(line, "moveall")) {
            w2c_moveAssignedGroups(&turn);
            puts("Finished assigned moves.");
            continue;
        }
        int select_army = sscanf(line, "select %d %c", &index, &tail) == 1;
        if (select_army || !strcmp(line, "next") || !strcmp(line, "skip")) {
            if (select_army) {
                if (index < 0 || index >= world.army_count || armies[index].owner != rules.current_side ||
                    !in_map(armies[index].position, 0)) {
                    puts("Choose an active army.");
                    continue;
                }
                w2c_selectArmyGroup(&turn, &armies[index]);
            } else if (!strcmp(line, "skip"))
                w2c_skipArmyGroup(&turn);
            else
                w2c_selectNextArmy(&turn);
            if (selection.leader)
                printf("Selected army %d at %d,%d.\n", (int)(selection.leader - armies),
                       selection.leader->position.x, selection.leader->position.y);
            else
                puts("No available army.");
            continue;
        }
        if (sscanf(line, "defend %d %c", &index, &tail) == 1) {
            if (index < 0 || index >= world.army_count || armies[index].owner != rules.current_side ||
                !in_map(armies[index].position, 0)) {
                puts("Choose an active army.");
                continue;
            }
            if (!w2c_selectArmyGroup(&turn, &armies[index]))
                continue;
            int count = world.group_count;
            w2c_defendSelectedArmies(&turn);
            printf("Ordered %d to defend at %d,%d.\n", count, armies[index].position.x, armies[index].position.y);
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
            if (dir == 8 || index < 0 || index >= world.army_count ||
                armies[index].owner != rules.current_side || !in_map(armies[index].position, 0)) {
                puts("Use step ARMY N|NE|E|SE|S|SW|W|NW with an active army.");
                continue;
            }
            if (!w2c_selectArmyGroup(&turn, &armies[index]))
                continue;
            int members = world.group_count;
            unsigned previous = combat.battle_number;
            int result = w2c_stepSelectedGroup(&turn, (uint8_t)dir);
            printf("Group of %d stepped %s (result %d).\n", members, directions[dir], result);
            if (combat.battle_number != previous)
                show_battle();
            continue;
        }
        if (sscanf(line, "move %d %d %d %c", &index, &x, &y, &tail) == 3) {
            W2cPoint p;
            p.x = (int16_t)x;
            p.y = (int16_t)y;
            if (index < 0 || index >= world.army_count || !in_map(p, 0) || x != p.x || y != p.y ||
                armies[index].owner != rules.current_side || !in_map(armies[index].position, 0)) {
                puts("Invalid army or destination.");
                continue;
            }
            memset(selection.armies, 0, sizeof(selection.armies));
            selection.leader = selection.armies[0] = &armies[index];
            w2c_stackMovementMode(&turn);
            int result = w2c_moveStack(&world, p, 1);
            if ((result == 5 && w2c_attackCity(&turn)) || (result == 3 && w2c_attackHostileArmy(&turn))) {
                show_battle();
                continue;
            }
            printf("Army %d now at %d,%d with %d movement points (result %d).\n", index,
                   armies[index].position.x, armies[index].position.y, armies[index].movement_points, result);
            continue;
        }
        if (sscanf(line, "build %d %d %c", &index, &x, &tail) == 2) {
            if (index < 0 || index >= rules.city_count || cities[index].owner != rules.current_side ||
                x < 1 || x > 4 || production[index].units[x - 1] < 0) {
                puts("That production order is unavailable.");
                continue;
            }
            int16_t selected = production[index].current;
            w2c_selectCityProductionSlot(&production[index], (int16_t)(x - 1), &selected);
            printf("City %d queued unit %d.\n", index, production[index].current);
            continue;
        }
        if (!strcmp(line, "cities")) {
            for (int i = 0; i < rules.city_count; ++i)
                if (cities[i].owner == rules.current_side)
                    printf("City %d: %.*s at %d,%d, production %d, remaining %d.\n", i, 16,
                           (char *)(scenario + 0x157d + 65 * i + 4), cities[i].position.x,
                           cities[i].position.y, production[i].current, production[i].remaining);
            continue;
        }
        puts("Use armies, cities, move ARMY X Y, step ARMY DIRECTION, select ARMY, portraits, join, split, toggle ARMY, portrait ARMY, route X Y, defend ARMY, skip, next, moveall, inventory HERO, "
             "drop HERO ITEM, take HERO ITEM, plant HERO, build CITY SLOT, end or quit.");
    }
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
    w2c_srand(&random_state, seed);
    tiles = calloc(CELLS, sizeof(*tiles));
    overlay = calloc(CELLS, sizeof(*overlay));
    new_world.explored = calloc(CELLS, 1);
    terrain = calloc(CELLS, sizeof(*terrain));
    armies = calloc(1000, sizeof(*armies));
    weights = calloc(CELLS, sizeof(*weights));
    if (!tiles || !overlay || !terrain || !armies || !weights || !new_world.explored) {
        fputs("Insufficient memory for the scenario.\n", stderr);
        return 1;
    }
    if (!read_file(argv[2], types, sizeof(types)))
        return 1;
    if (saved) {
        if (!read_save(argv[1])) {
            fputs("Unsupported or truncated Classic save.\n", stderr);
            return 1;
        }
    } else if (!read_scenario_file(argv[1], ".SCN", scenario, sizeof(scenario)) ||
               !read_scenario_file(argv[1], ".MAP", tiles, CELLS * sizeof(*tiles)) ||
               !read_scenario_file(argv[1], ".RD", overlay, CELLS * sizeof(*overlay)) ||
               !read_item_file(argv[1]))
        return 1;
    if (enable_quests)
        scenario[0x11e] |= 1;
    if (!connect_scenario(strcmp(argv[3], "1.11") == 0, strcmp(argv[3], "1.02") != 0, saved, argv[2])) {
        fputs("Unsupported Classic scenario or save.\n", stderr);
        return 1;
    }
    int count = 0;
    for (int i = 0; i < world.army_count; ++i)
        count += armies[i].owner != 255;
    printf("Classic %s: %d cities, %d %sarmies.\n", argv[3], rules.city_count, count,
           saved ? "" : "starting ");
    if (!saved)
        w2c_turnLoop(&turn);
    if (!saved && choice >= 0 && chosen_city < 0) {
        fputs("That production slot is unavailable.\n", stderr);
        return 1;
    }
    if (play) {
#ifdef _WIN32
        if (board_mode == 1 || (board_mode == 0 && _isatty(_fileno(stdin)))) {
            W2cBoardNames labels = {0};
            for (int i = 0; i < rules.city_count; ++i)
                memcpy(labels.city[i], scenario + 0x157d + 65 * i + 4, 16);
            for (int i = 0; i < W2C_UNIT_TYPES; ++i) {
                uint8_t row[W2C_TYPE_BYTES];
                w2c_armytypeLookup(types, (int16_t)i, row);
                memcpy(labels.unit[i], row + 2, 20);
            }
            return w2c_playBoardWindow(&turn, argv[2], &labels) ? 0 : 1;
        }
#endif
        command_loop();
    }
    return 0;
}
