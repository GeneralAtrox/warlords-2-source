/* Console adapter for the recovered Classic city setup and opening human turn. */
#include "startup.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CELLS = W2C_MAP_WIDTH * W2C_MAP_HEIGHT, MAX_CITIES = 100, MAX_SITES = 40 };
static uint8_t scenario[12001], *overlay, *terrain, types[W2C_UNIT_TYPES * W2C_TYPE_BYTES];
static uint16_t *tiles;
static uint8_t defence[MAX_CITIES], traits[W2C_UNIT_TYPES * 6], diplomacy[64], fly[W2C_UNIT_TYPES];
static W2cCity cities[MAX_CITIES];
static W2cSite sites[MAX_SITES];
static W2cItem items[22];
static W2cCityProduction production[MAX_CITIES];
static W2cSelectedArmy *armies;
static W2cTurn turn;
static W2cArmyWorld world;
static W2cSelection selection;
static W2cMovement movement;
static W2cSearch rules;
static uint32_t seed = 1;
static int choice = -1, chosen_city = -1;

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

static int in_map(W2cPoint p, int margin)
{
    return p.x >= 0 && p.y >= 0 && p.x < W2C_MAP_WIDTH - margin && p.y < W2C_MAP_HEIGHT - margin;
}

/* Host supplies deterministic rolls for a repeatable session. */
static int16_t roll(void *context, int16_t faces, int16_t adjustment)
{
    (void)context;
    seed = seed * 1664525UL + 1013904223UL;
    return (int16_t)(1 + (seed >> 16) % (uint16_t)faces + adjustment);
}

static int16_t service(W2cTurn *t, W2cTurnEvent event, int16_t arg)
{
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
        if (choice >= 0 && production[city].units[choice] >= 0 &&
            w2c_setCityProduction(t, city, production[city].units[choice], 0, -1)) {
            chosen_city = city;
            printf("Queued unit %d in slot %d; %d turn%s remaining.\n", production[city].current, choice + 1,
                   production[city].remaining, production[city].remaining == 1 ? "" : "s");
        }
    }
    return 0;
}

static int connect_scenario(int later, int validate_homes)
{
    static const int16_t costs[12] = {1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2};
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
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &rules;
    world.tiles = tiles;
    world.armies = armies;
    world.army_capacity = 1000;
    world.army_count = 10;
    world.sites = sites;
    world.strength = (const int8_t *)(scenario + 0x60b);
    world.diplomacy = diplomacy;
    world.can_fly = fly;
    turn.diplomacy = diplomacy;
    memcpy(diplomacy, scenario + 0x153b, 64);
    movement.map.tiles = tiles;
    movement.map.move_cost = costs;
    movement.map.classes = scenario + 0x710;
    movement.terrain = terrain;
    movement.memory_ready = 1;
    rules.edition = later ? W2C_CLASSIC_111 : W2C_CLASSIC_102;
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
    turn.round = 1;
    for (int i = 0; i < 8; ++i) {
        turn.levels[i] = word(scenario + 0xd0 + 2 * i);
        turn.enhanced[i] = word(scenario + 0xf0 + 2 * i);
        turn.active[i] = word(scenario + 0x137 + 2 * i);
        turn.home[i] = point(scenario + 0x189 + 20 * i);
        turn.order[i] = word(scenario + 0x163 + 2 * i);
        if (validate_homes && w2c_getCityAt(&turn, turn.home[i]) < 0) {
            turn.levels[i] = 1;
            turn.active[i] = 0;
        }
        turn.gold[i] = turn.active[i] ? word(scenario + 0x185 + 20 * i) : 0;
    }
    rules.current_side = word(scenario + 0x110);
    if (rules.current_side < 0 || rules.current_side >= 8 || !turn.active[rules.current_side] ||
        turn.levels[rules.current_side] == 1)
        return 0;
    for (int i = 0; i < 1000; ++i) {
        armies[i].owner = 255;
        armies[i].position.x = armies[i].position.y = -1;
    }
    w2c_buildArmyMoveFlags(types, traits);
    for (int i = 0; i < 29; ++i)
        fly[i] = traits[i * 6];
    W2cStartup start = {&turn, cities, defence, types, 0, roll, NULL};
    start.distribute_cities = word(scenario + 0x128);
    w2c_setupCapitals(&start);
    w2c_setupGarrisons(&start);
    w2c_diplomacyInit(&turn, word(scenario + 0x11c));
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 5 ||
        (strcmp(argv[3], "1.02") && strcmp(argv[3], "1.02a") && strcmp(argv[3], "1.11"))) {
        fputs("Usage: W2START scenario-prefix armytype.dat 1.02|1.02a|1.11 [slot 1-4]\n", stderr);
        return 2;
    }
    if (argc == 5) {
        if (argv[4][0] < '1' || argv[4][0] > '4' || argv[4][1]) {
            fputs("Select slot 1 to 4.\n", stderr);
            return 2;
        }
        choice = argv[4][0] - '1';
    }
    tiles = calloc(CELLS, sizeof(*tiles));
    overlay = calloc(CELLS, sizeof(*overlay));
    terrain = calloc(CELLS, sizeof(*terrain));
    armies = calloc(1000, sizeof(*armies));
    if (!tiles || !overlay || !terrain || !armies) {
        fputs("Insufficient memory for the scenario.\n", stderr);
        return 1;
    }
    if (!read_scenario_file(argv[1], ".SCN", scenario, sizeof(scenario)) ||
        !read_scenario_file(argv[1], ".MAP", tiles, CELLS * sizeof(*tiles)) ||
        !read_scenario_file(argv[1], ".RD", overlay, CELLS * sizeof(*overlay)) ||
        !read_file(argv[2], types, sizeof(types)))
        return 1;
    if (!connect_scenario(strcmp(argv[3], "1.11") == 0, strcmp(argv[3], "1.02") != 0)) {
        fputs("Unsupported Classic scenario data or opening computer side.\n", stderr);
        return 1;
    }
    int count = 0;
    for (int i = 0; i < world.army_count; ++i)
        count += armies[i].owner != 255;
    printf("Classic %s: %d cities, %d starting armies.\n", argv[3], rules.city_count, count);
    w2c_turnLoop(&turn);
    if (choice >= 0 && chosen_city < 0) {
        fputs("That production slot is unavailable.\n", stderr);
        return 1;
    }
    return 0;
}
