/* The Classic world in memory: the scenario segment, map, armies, cities and
 * the rule blocks that point into them, loaded from a scenario or a save and
 * connected for play. Shared by W2START (console and board window) and WAR2's
 * game screen; moved here unchanged from scenario_start.c. */
#include "game_world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static W2cGame *const g = &w2c_game;

W2cGame w2c_game;

int w2c_gameAllocate(void)
{
    g->tiles = calloc(W2C_GAME_CELLS, sizeof(*g->tiles));
    g->overlay = calloc(W2C_GAME_CELLS, sizeof(*g->overlay));
    g->new_world.explored = calloc(W2C_GAME_CELLS, 1);
    g->terrain = calloc(W2C_GAME_CELLS, sizeof(*g->terrain));
    g->armies = calloc(1000, sizeof(*g->armies));
    g->weights = calloc(W2C_GAME_CELLS, sizeof(*g->weights));
    return g->tiles && g->overlay && g->terrain && g->armies && g->weights && g->new_world.explored;
}

static uint32_t game_movement_event(W2cArmyWorld *moving, W2cMoveEvent event, W2cPoint position)
{
    if (event == W2C_REVEAL_TILE && moving->selection->movement->search->computer_turn)
        return (uint32_t)w2c_revealComputerSearchStep(&g->turn, position);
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

int w2c_gameInMap(W2cPoint p, int margin)
{
    return p.x >= 0 && p.y >= 0 && p.x < W2C_MAP_WIDTH - margin && p.y < W2C_MAP_HEIGHT - margin;
}

int16_t w2c_gameRoll(void *context, int16_t faces, int16_t adjustment)
{
    (void)context;
    return w2c_dice(&g->random_state, 1, faces, adjustment);
}

static size_t directory_length(const char *path, size_t end)
{
    while (end && path[end - 1] != '/' && path[end - 1] != '\\')
        --end;
    return end;
}

static void connect_combat(void)
{
    g->turn.computer = &g->computer;
    g->computer.combat = &g->combat;
    g->combat.cities = g->cities;
    w2c_readHeroBattleRecords(&g->hero_records, g->scenario);
    g->combat.heroes = &g->hero_records;
    g->combat.strength_bonus_limit = word(g->scenario + 0x112);
    g->combat.alternate_dice = word(g->scenario + 0x126);
    g->combat.allow_raze = g->rules.edition != W2C_CLASSIC_111 || word(g->scenario + 0x114);
    for (int owner = 0; owner < 8; ++owner)
        for (int opponent = 0; opponent < 8; ++opponent)
            for (int kind = 0; kind < 5; ++kind)
                g->combat.losses[owner][opponent][kind] =
                    word(g->scenario + 0x1163 + 2 * (40 * owner + 5 * opponent + kind));
    g->computer.random = &g->random_state;
    g->computer.unit_grades = (int8_t *)(g->scenario + 0x60b);
    g->computer.unit_records = g->types;
    g->computer.city_defence = g->defence;
    g->computer.distribute_cities = word(g->scenario + 0x128);
    for (int side = 0; side < 8; ++side) {
        g->computer.personality[side] = word(g->scenario + 0xc0 + 2 * side);
        g->computer.quest_active[side] = word(g->scenario + 0x1103 + 12 * side);
        g->computer.quest_type[side] = word(g->scenario + 0x1105 + 12 * side);
        g->computer.quest_hero[side] = word(g->scenario + 0x1107 + 12 * side);
        g->computer.quest_target[side] = word(g->scenario + 0x1109 + 12 * side);
        g->computer.quest_goal[side] = word(g->scenario + 0x110b + 12 * side);
        g->computer.quest_progress[side] = word(g->scenario + 0x110d + 12 * side);
    }
    g->computer.quest_game_ended = word(g->scenario + 0x15b);
}

/* Each computer side's card, CARDS\<K|L|W><leader>.CRD beside army_path's folder. */
static int read_cards(const char *army_path)
{
    size_t dir = directory_length(army_path, strlen(army_path));
    size_t root = dir ? directory_length(army_path, dir - 1) : 0;
    for (int side = 0; side < 8; ++side) {
        if (!g->turn.active[side] || g->turn.levels[side] != 1)
            continue;
        int index = word(g->scenario + 0xe0 + 2 * side);
        int kind = g->computer.personality[side];
        char path[512];
        if (index < 0 || index > 999 || kind < 0 || kind > 2 || root + 16 >= sizeof(path))
            return 0;
        memcpy(path, army_path, root);
        sprintf(path + root, "CARDS/%c%03d.CRD", "KLW"[kind], index);
        if (!w2c_gameReadFile(path, g->computer.card[side], W2C_CARD_BYTES))
            return 0;
        int plans = word(g->computer.card[side] + 8);
        if (plans < 0 || plans > 4)
            return 0;
    }
    return 1;
}

static int setup_computers(const char *army_path)
{
    connect_combat();
    if (!w2c_configureSetupSides(&g->turn, g->cities) || !read_cards(army_path))
        return 0;
    w2c_initComputerPlayers(&g->turn);
    return 1;
}

int w2c_gameConnect(W2cSearchEdition edition, int saved, int prepared, const char *army_path)
{
    static const int16_t costs[12] = {1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2};
    if (!saved && !prepared)
        w2c_prepareScenarioData(g->scenario);
    g->rules.city_count = word(g->scenario + 0x157b);
    g->world.site_count = word(g->scenario + 0x80f);
    if (g->rules.city_count < 1 || g->rules.city_count > W2C_GAME_CITIES || g->world.site_count < 0 ||
        g->world.site_count > W2C_GAME_SITES)
        return 0;
    for (unsigned i = 0; i < (unsigned)W2C_GAME_CELLS; ++i) {
        uint8_t *bytes = (uint8_t *)&g->tiles[i];
        g->tiles[i] = (uint16_t)word(bytes);
        if (g->scenario[0x710 + (uint8_t)g->tiles[i]] >= 12)
            return 0;
    }
    for (int i = 0; i < 29; ++i) {
        int id = word(g->types + i * 62);
        if (id < 0 || id >= 29)
            return 0;
        for (int j = 0; j < i; ++j)
            if (word(g->types + j * 62) == id)
                return 0;
    }
    for (int i = 0; i < g->rules.city_count; ++i) {
        const uint8_t *row = g->scenario + 0x157d + 65 * i;
        W2cCityProduction *q = &g->production[i];
        g->cities[i].position = point(row);
        g->cities[i].owner = row[21];
        g->new_world.region[i] = row[47];
        if (!w2c_gameInMap(g->cities[i].position, 1) || (g->cities[i].owner > 7 && g->cities[i].owner != 15))
            return 0;
        g->defence[i] = row[20];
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
    for (int i = 0; i < g->world.site_count; ++i) {
        const uint8_t *row = g->scenario + 0x811 + 31 * i;
        g->sites[i].position = point(row);
        if (!w2c_gameInMap(g->sites[i].position, 0))
            return 0;
        g->sites[i].type = row[24];
        g->site_contents[i] = row[25];
        g->site_guards[i] = row[26];
        g->sites[i].rich = (uint16_t)word(row + 27);
        g->sites[i].revealed_to = (uint16_t)word(row + 29);
    }
    for (int i = 0; i < 22; ++i) {
        const uint8_t *row = g->scenario + 0xce9 + 29 * i;
        memcpy(g->items[i].name, row, 20);
        g->items[i].power = (int8_t)row[20];
        g->items[i].amount = (int8_t)row[21];
        g->items[i].location = (int8_t)row[22];
        g->items[i].carrier = word(row + 23);
        W2cPoint p = point(row + 25);
        g->items[i].x = p.x;
        g->items[i].y = p.y;
        if (g->items[i].location == 1 && !w2c_gameInMap(p, 0))
            return 0;
    }
    g->turn.world = &g->world;
    g->turn.world_map = &g->new_world;
    g->new_world.overlay = g->overlay;
    g->world.selection = &g->selection;
    g->world.event = game_movement_event;
    g->selection.movement = &g->movement;
    g->movement.search = &g->rules;
    g->world.tiles = g->tiles;
    g->world.armies = g->armies;
    g->world.army_capacity = 1000;
    g->world.army_count = 10;
    g->world.sites = g->sites;
    g->ruins.contents = g->site_contents;
    g->ruins.guards = g->site_guards;
    g->turn.ruins = &g->ruins;
    for (int i = 0; i < 10; ++i)
        g->ruins.guardian_strength[i] = word(g->scenario + 0x1007 + 2 * i);
    g->world.strength = (const int8_t *)(g->scenario + 0x60b);
    g->world.diplomacy = g->diplomacy;
    g->world.can_fly = g->fly;
    g->turn.diplomacy = g->diplomacy;
    memcpy(g->diplomacy, g->scenario + 0x153b, sizeof(g->diplomacy));
    g->movement.map.tiles = g->tiles;
    g->movement.map.move_cost = costs;
    g->movement.map.classes = g->scenario + 0x710;
    g->movement.terrain = g->terrain;
    g->movement.weights = g->weights;
    g->movement.cache = &g->cache;
    g->selection.notify = g->notify;
    g->movement.memory_ready = 1;
    g->rules.edition = edition;
    g->rules.visibility = g->overlay;
    g->rules.cities = g->cities;
    g->turn.economy.items = g->items;
    g->turn.production = g->production;
    g->turn.unit_traits = g->traits;
    g->turn.neutral_level = word(g->scenario + 0x11a);
    if (g->turn.neutral_level < 0 || g->turn.neutral_level > 3)
        return 0;
    g->turn.hide_sites = word(g->scenario + 0x11e);
    g->turn.tutorial = word(g->scenario + 0x12e);
    g->turn.tutorial_flags = g->scenario[0x134];
    g->turn.service = g->service;
    g->turn.view_exposed = g->scenario + 0x159;
    g->turn.round = saved ? (uint16_t)word(g->scenario + 0x135) : 1;
    g->turn.random_order = word(g->scenario + 0x122);
    g->rules.hidden_map = word(g->scenario + 0x124);
    g->turn.order_index = word(g->scenario + 0x173);
    g->turn.new_round = word(g->scenario + 0x118);
    for (int i = 0; i < 8; ++i) {
        g->turn.levels[i] = word(g->scenario + 0xd0 + 2 * i);
        g->turn.enhanced[i] = word(g->scenario + 0xf0 + 2 * i);
        g->turn.active[i] = word(g->scenario + 0x137 + 2 * i);
        g->turn.home[i] = point(g->scenario + 0x189 + 20 * i);
        g->turn.capitol[i] = point(g->scenario + 0x193 + 20 * i);
        g->turn.diplomacy_score[i] = word(g->scenario + 0x10e3 + 2 * i);
        g->turn.order[i] = word(g->scenario + 0x163 + 2 * i);
        g->new_world.exposed[i] = word(g->scenario + 0x147 + 2 * i);
        g->turn.gold[i] = (saved || g->turn.active[i]) ? word(g->scenario + 0x185 + 20 * i) : 0;
    }
    g->rules.current_side = word(g->scenario + 0x110);
    if (g->rules.current_side < 0 || g->rules.current_side >= 8 || !g->turn.active[g->rules.current_side] ||
        g->turn.levels[g->rules.current_side] == 1)
        return 0;
    if (saved) {
        /* 7721:0414: the computer records and the city links come from the save (623c:0dff), the cards again
           from CARDS; the eight words at 0x10f3 are the sides' targets. */
        for (int i = 0; i < 8; ++i)
            g->new_world.target[i] = word(g->scenario + 0x10f3 + 2 * i);
        if (g->saved_opponent_records) {
            connect_combat();
            if (!read_cards(army_path))
                return 0;
        }
        g->new_world.diplomacy_enabled = word(g->scenario + 0x11c);
        g->new_world.military_advisor = word(g->scenario + 0x12c);
        g->new_world.viewport = point(g->scenario + 0x17d);
        g->selection.viewport.x = word(g->scenario + 0x177);
        g->selection.viewport.y = word(g->scenario + 0x175);
        w2c_buildArmyMoveFlags(g->types, g->traits);
        for (int i = 0; i < 29; ++i)
            g->fly[i] = g->traits[i * 6];
        unsigned seen = 0;
        for (int i = 0; i < 8; ++i) {
            if (g->turn.order[i] < 0 || g->turn.order[i] > 7 || (seen & (1U << g->turn.order[i])))
                return 0;
            seen |= 1U << g->turn.order[i];
        }
        g->world.army_count = word(g->scenario + 0x181);
        if (g->world.army_count < 0 || g->world.army_count > 1000 || g->turn.order_index < 0 || g->turn.order_index > 8)
            return 0;
        w2c_setTerrain(&g->movement, g->rules.current_side, 1);
        g->turn.displayed_side = g->rules.current_side;
        return 1;
    }
    if (!setup_computers(army_path))
        return 0;
    w2c_setTurnOrder(&g->turn);
    w2c_nextSide(&g->turn);
    W2cStartup start = {&g->turn, g->cities, g->defence, g->types, 0, w2c_gameRoll, NULL};
    start.distribute_cities = word(g->scenario + 0x128);
    W2cSiteSetup site_setup = {g->sites, g->items, g->site_contents, g->site_guards, NULL, 0, &g->random_state};
    site_setup.item_file = g->item_pool_bytes ? g->item_pool : NULL;
    site_setup.item_bytes = g->item_pool_bytes;
    g->new_world.unit_traits = g->traits;
    g->new_world.human_advantage = word(g->scenario + 0x116);
    g->new_world.diplomacy_enabled = word(g->scenario + 0x11c);
    g->new_world.military_advisor = word(g->scenario + 0x12c);
    if (!w2c_startNewWorld(&start, &site_setup, &g->new_world))
        return 0;
    for (int i = 0; i < 29; ++i)
        g->fly[i] = g->traits[i * 6];
    return 1;
}
