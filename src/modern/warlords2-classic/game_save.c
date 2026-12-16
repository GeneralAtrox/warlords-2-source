#include "game_save.h"
#include "computer_turn_full.h"
#include "image_bridge.h"
#include "in_game_lanes.h"
#include "lane4_calls.h"
#include "save_game_writer.h"
#include <stdlib.h>
#include <string.h>

enum { SCENARIO_BYTES = 12001, ARMY_SLOTS = 1000, MAP_BYTES = 2 * W2C_GAME_CELLS, SHARED_BYTES = 0x4b0 };

static void put(uint8_t *scenario, unsigned offset, int value)
{
    w2c_bridgePut(scenario, offset, (int16_t)value);
}

static void store_cities(const W2cGame *g, uint8_t *s)
{
    for (int i = 0; i < g->rules.city_count; ++i) {
        uint8_t *row = s + 0x157d + 65 * i;
        const W2cCityProduction *q = &g->production[i];
        w2c_bridgePutPoint(row, 0, g->cities[i].position);
        row[20] = g->defence[i];
        row[21] = g->cities[i].owner;
        memcpy(row + 22, q->units, 4);
        memcpy(row + 26, q->time, 4);
        memcpy(row + 30, q->strength, 4);
        memcpy(row + 34, q->movement, 4);
        memcpy(row + 38, q->cost, 4);
        put(row, 42, q->income);
        row[44] = (uint8_t)q->current;
        row[45] = (uint8_t)q->remaining;
        row[47] = g->new_world.region[i];
        row[48] = (uint8_t)q->active;
        put(row, 49, q->vectoring);
        w2c_bridgePutPoint(row, 51, q->vector_target);
    }
}

static void store_sites_and_items(const W2cGame *g, uint8_t *s)
{
    for (int i = 0; i < g->world.site_count; ++i) {
        uint8_t *row = s + 0x811 + 31 * i;
        w2c_bridgePutPoint(row, 0, g->sites[i].position);
        row[24] = g->sites[i].type;
        row[25] = g->site_contents[i];
        row[26] = g->site_guards[i];
        put(row, 27, g->sites[i].rich);
        put(row, 29, g->sites[i].revealed_to);
    }
    for (int i = 0; i < 22; ++i) {
        uint8_t *row = s + 0xce9 + 29 * i;
        const W2cItem *item = &g->items[i];
        memcpy(row, item->name, 20);
        row[20] = (uint8_t)item->power;
        row[21] = (uint8_t)item->amount;
        row[22] = (uint8_t)item->location;
        put(row, 23, item->carrier);
        put(row, 25, item->x);
        put(row, 27, item->y);
    }
}

static void store_sides(const W2cGame *g, uint8_t *s)
{
    const W2cTurn *t = &g->turn;
    const W2cComputer *ai = &g->computer;
    for (unsigned i = 0; i < 8; ++i) {
        put(s, 0xd0 + 2 * i, t->levels[i]);
        put(s, 0xf0 + 2 * i, t->enhanced[i]);
        put(s, 0x137 + 2 * i, t->active[i]);
        put(s, 0x147 + 2 * i, g->new_world.exposed[i]);
        put(s, 0x163 + 2 * i, t->order[i]);
        put(s, 0x185 + 20 * i, t->gold[i]);
        w2c_bridgePutPoint(s, 0x189 + 20 * i, t->home[i]);
        w2c_bridgePutPoint(s, 0x193 + 20 * i, t->capitol[i]);
        put(s, 0x10e3 + 2 * i, t->diplomacy_score[i]);
        put(s, 0x10f3 + 2 * i, g->new_world.target[i]);
    }
    /* Quests and battle losses live in the computer and combat models once w2c_gameConnect has joined them. */
    for (unsigned i = 0; t->computer && i < 8; ++i) {
        put(s, 0x1103 + 12 * i, ai->quest_active[i]);
        put(s, 0x1105 + 12 * i, ai->quest_type[i]);
        put(s, 0x1107 + 12 * i, ai->quest_hero[i]);
        put(s, 0x1109 + 12 * i, ai->quest_target[i]);
        put(s, 0x110b + 12 * i, ai->quest_goal[i]);
        put(s, 0x110d + 12 * i, ai->quest_progress[i]);
    }
    for (unsigned i = 0; t->computer && i < 8 * 8 * 5; ++i)
        put(s, 0x1163 + 2 * i, g->combat.losses[i / 40][i / 5 % 8][i % 5]);
    memcpy(s + 0x153b, g->diplomacy, 64);
}

static void store_heroes(const W2cHeroBattleRecords *h, uint8_t *s)
{
    memcpy(s + 0x223, h->name, sizeof(h->name));
    for (unsigned i = 0; i < 40; ++i) put(s, 0x543 + 2 * i, h->active[i]);
    memcpy(s + 0x5e3, h->advancement, sizeof(h->advancement));
    memcpy(s + 0x13e3, h->history, sizeof(h->history));
}

void w2c_storeGameScenario(const W2cGame *g, uint8_t scenario[12001])
{
    const W2cTurn *t = &g->turn;
    W2cPoint view = g->new_world.viewport;
    if (scenario != g->scenario) memcpy(scenario, g->scenario, SCENARIO_BYTES);
    store_cities(g, scenario);
    store_sites_and_items(g, scenario);
    store_sides(g, scenario);
    if (t->computer) store_heroes(&g->hero_records, scenario);
    put(scenario, 0x110, g->rules.current_side);
    put(scenario, 0x118, t->new_round);
    scenario[0x134] = t->tutorial_flags;
    put(scenario, 0x135, t->round);
    put(scenario, 0x157, t->stop_flag);
    put(scenario, 0x15b, t->game_over);
    put(scenario, 0x15d, t->surrender_pending);
    put(scenario, 0x15f, t->surrender_shown);
    put(scenario, 0x173, t->order_index);
    put(scenario, 0x175, view.y - 4);
    put(scenario, 0x177, view.x - 4);
    put(scenario, 0x179, view.y + 4);
    put(scenario, 0x17b, view.x + 4);
    w2c_bridgePutPoint(scenario, 0x17d, view);
    put(scenario, 0x181, g->world.army_count);
}

static void store_text(uint8_t *to, const char *from, size_t size)
{
    size_t length = strlen(from);
    memset(to, 0, size);
    memcpy(to, from, length < size ? length : size);
}

void w2c_storeScenarioRecord(const W2cScenario *s, uint8_t record[84])
{
    memset(record, 0, 84);
    store_text(record, s->name, 20);
    store_text(record + 0x14, s->folder, 8);
    store_text(record + 0x1c, s->description, 30);
    put(record, 0x3a, s->unknown_3a);
    store_text(record + 0x3c, s->scenario, 8);
    store_text(record + 0x44, s->picture, 8);
    put(record, 0x4c, s->cities);
    put(record, 0x4e, s->ruins);
    put(record, 0x50, s->players);
}

/* What 7721:0a46 calls to finish: 7721:0f4c on the slot names, and 623c:0da9 on the live computer players, whose
 * records keep the original's 0x42c-byte layout. */
static W2cSlots slots;

void w2c_l4WriteGameNames(void)
{
    uint8_t work[0x50];
    w2c_writeSavedGameNames((const uint8_t *)&slots, work);
}

void w2c_l4SaveComputers(int16_t file)
{
    static uint8_t shared[SHARED_BYTES];
    W2cGame *g = &w2c_game;
    uint8_t *sides[8];
    for (int i = 0; i < 8; ++i) sides[i] = (uint8_t *)&g->computer.player[i];
    memcpy(shared, g->new_world.neighbour, sizeof(g->new_world.neighbour));
    memcpy(shared + sizeof(g->new_world.neighbour), g->new_world.cost, sizeof(g->new_world.cost));
    w2c_bindAiWorkspaces(sides, shared, g->rules.current_side, NULL);
    w2c_saveSideAiWorkspaces(file);
}

typedef char check_player[sizeof(W2cAIPlayer) == 0x42c ? 1 : -1];
typedef char check_slots[sizeof(W2cSlots) == 160 ? 1 : -1];

int w2c_saveRunningGame(const W2cDataFiles *files, int slot, const char *name, const W2cScenario *scenario)
{
    W2cGame *g = &w2c_game;
    uint8_t record[84], chosen[2] = {(uint8_t)slot, 0}, seen[8] = {0}, work[600];
    char short_name[W2C_SLOT_NAME];
    if (slot < 0 || slot >= W2C_SLOTS || !g->armies) return 0;
    uint8_t *map = malloc(MAP_BYTES + ARMY_SLOTS * W2C_BRIDGE_ARMY);
    if (!map) return 0;
    for (unsigned i = 0; i < W2C_GAME_CELLS; ++i) w2c_bridgePut(map, 2 * i, (int16_t)g->tiles[i]);
    for (int i = 0; i < ARMY_SLOTS; ++i) w2c_bridgeArmyOut(&g->armies[i], map + MAP_BYTES + W2C_BRIDGE_ARMY * i);
    w2c_storeGameScenario(g, g->scenario);
    w2c_storeScenarioRecord(scenario, record);
    strncpy(short_name, name, sizeof(short_name) - 1);
    short_name[sizeof(short_name) - 1] = 0;
    w2c_bindDataFiles(files);
    w2c_readSavedGameNames(files->saves, &slots);
    uint32_t layer = w2c_dataBlock(g->new_world.explored, W2C_GAME_CELLS);
    l4_putLong(seen, 4, layer);
    (void)w2c_dataWriteFailed();
    w2c_saveGameToSlotOrFile(w2c_dataText(short_name), 0, 0, chosen, (uint8_t *)&slots, record, g->scenario, map,
        g->overlay, seen, work);
    w2c_l4Free(layer);
    free(map);
    return !w2c_dataWriteFailed();
}
