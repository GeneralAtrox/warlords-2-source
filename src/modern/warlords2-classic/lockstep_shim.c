/* Headless native side of tools/lockstep_match.py (comparison library only). It boots a shipped Classic 1.02
 * scenario with the LIVE loader (game_world.c's w2c_gameConnect), steps the LIVE turn model one side-turn at a
 * time (turn.c's w2c_turnLoop with stop_after_computer, play.c's w2c_endTurn for a human seat) and exposes the
 * state in the original's byte layout. No game rule lives here.
 *
 * The compare target does not list game_world.c and game_files.c (they are core-only), so they are compiled
 * into this file under private names; every other function is the compare library's own. The one change to
 * the start of play is the setup screen's choice: seats from `humans` on are computer players (level 1),
 * applied where the original's start_game_from_setup (7bab:0cfe) reads them, before the computer cards load.
 * w2c_gameConnect itself refuses a scenario whose stored current side is a computer seat, so the choice
 * cannot be made in the scenario bytes. */
#define w2c_game w2c_lockstepGame
#define w2c_gameAllocate w2c_lockstepAllocate
#define w2c_gameReadFile w2c_lockstepReadFile
#define w2c_gameReadScenarioFile w2c_lockstepReadScenarioFile
#define w2c_gameReadItems w2c_lockstepReadItems
#define w2c_gameInMap w2c_lockstepInMap
#define w2c_gameRoll w2c_lockstepRoll
#define w2c_gameReadSave w2c_lockstepReadSave
#define w2c_gameConnect w2c_lockstepConnect
#define w2c_configureSetupSides w2c_lockstepSetupSides
#include "game_world.c"
#define g lockstep_files_game
#define word lockstep_files_word
#define point lockstep_files_point
#include "game_files.c"
#undef g
#undef word
#undef point
#undef w2c_configureSetupSides
#include "image_bridge.h"
#include "turn.h"

int w2c_configureSetupSides(W2cTurn *turn, W2cCity *cities);

/* One field of the comparison: `size` bytes at `data`, the original's bytes at `offset` in `region`
 * (scn 3c04:0, army pool, tiles, seen, fog, ai, rng, income, upkeep, owned, graph). */
typedef struct {
    const char *name;
    const void *data;
    size_t size;
    const char *region;
    int offset;
} W2cLockstepField;

enum { SCN_BYTES = 12001, ARMY_BYTES = 22, ARMY_SLOTS = 1000, AI_BYTES = 1068 };

static W2cGame *const game = &w2c_lockstepGame;
static uint8_t scn[SCN_BYTES], army_rows[ARMY_SLOTS * ARMY_BYTES];
static int humans, opened, human_open;

int w2c_lockstepSetupSides(W2cTurn *turn, W2cCity *cities)
{
    for (int i = humans; i < 8; ++i)
        turn->levels[i] = 1;
    return w2c_configureSetupSides(turn, cities);
}

/* The dice the console and the board window answer; the rest is presentation. */
static int16_t service(W2cTurn *turn, W2cTurnEvent event, int16_t arg)
{
    (void)turn;
    if (event == W2C_ROLL_DIPLOMACY)
        return w2c_lockstepRoll(NULL, arg, 0);
    if (event == W2C_ROLL_SIDE)
        return w2c_lockstepRoll(NULL, arg, -1);
    if (event == W2C_ROLL_RECRUIT_OFFSET)
        return w2c_lockstepRoll(NULL, arg, -2);
    return 0;
}

static void put(unsigned offset, int value)
{
    w2c_bridgePut(scn, offset, (int16_t)value);
}

static void put_cities(void)
{
    for (int i = 0; i < game->rules.city_count; ++i) {
        unsigned row = 0x157d + 65u * (unsigned)i;
        const W2cCityProduction *q = &game->production[i];
        w2c_bridgePutPoint(scn, row, game->cities[i].position);
        scn[row + 20] = game->defence[i];
        scn[row + 21] = game->cities[i].owner;
        memcpy(scn + row + 22, q->units, 4);
        memcpy(scn + row + 26, q->time, 4);
        memcpy(scn + row + 30, q->strength, 4);
        memcpy(scn + row + 34, q->movement, 4);
        memcpy(scn + row + 38, q->cost, 4);
        put(row + 42, q->income);
        scn[row + 44] = (uint8_t)q->current;
        scn[row + 45] = (uint8_t)q->remaining;
        scn[row + 47] = game->new_world.region[i];
        scn[row + 48] = (uint8_t)q->active;
        put(row + 49, q->vectoring);
        w2c_bridgePutPoint(scn, row + 51, q->vector_target);
    }
}

static void put_sites_and_items(void)
{
    for (int i = 0; i < game->world.site_count; ++i) {
        unsigned row = 0x811 + 31u * (unsigned)i;
        w2c_bridgePutPoint(scn, row, game->sites[i].position);
        scn[row + 24] = game->sites[i].type;
        scn[row + 25] = game->site_contents[i];
        scn[row + 26] = game->site_guards[i];
        put(row + 27, game->sites[i].rich);
        put(row + 29, game->sites[i].revealed_to);
    }
    for (int i = 0; i < 22; ++i) {
        unsigned row = 0xce9 + 29u * (unsigned)i;
        const W2cItem *item = &game->items[i];
        memcpy(scn + row, item->name, 20);
        scn[row + 20] = (uint8_t)item->power;
        scn[row + 21] = (uint8_t)item->amount;
        scn[row + 22] = (uint8_t)item->location;
        put(row + 23, item->carrier);
        put(row + 25, item->x);
        put(row + 27, item->y);
    }
}

static void put_sides(void)
{
    const W2cTurn *t = &game->turn;
    const W2cComputer *ai = &game->computer;
    for (unsigned i = 0; i < 8; ++i) {
        put(0xc0 + 2 * i, ai->personality[i]);
        put(0xd0 + 2 * i, t->levels[i]);
        put(0xf0 + 2 * i, t->enhanced[i]);
        put(0x137 + 2 * i, t->active[i]);
        put(0x147 + 2 * i, game->new_world.exposed[i]);
        put(0x163 + 2 * i, t->order[i]);
        put(0x185 + 20 * i, t->gold[i]);
        w2c_bridgePutPoint(scn, 0x189 + 20 * i, t->home[i]);
        w2c_bridgePutPoint(scn, 0x193 + 20 * i, t->capitol[i]);
        put(0x10e3 + 2 * i, t->diplomacy_score[i]);
        put(0x10f3 + 2 * i, game->new_world.target[i]);
        put(0x1103 + 12 * i, ai->quest_active[i]);
        put(0x1105 + 12 * i, ai->quest_type[i]);
        put(0x1107 + 12 * i, ai->quest_hero[i]);
        put(0x1109 + 12 * i, ai->quest_target[i]);
        put(0x110b + 12 * i, ai->quest_goal[i]);
        put(0x110d + 12 * i, ai->quest_progress[i]);
    }
    W2cPoint view = game->new_world.viewport;
    static const unsigned words[] = {0x110, 0x118, 0x135, 0x157, 0x15b, 0x15d, 0x173, 0x181};
    const int values[] = {game->rules.current_side, t->new_round, t->round, t->stop_flag, t->game_over,
                          t->surrender_pending, t->order_index, game->world.army_count};
    for (unsigned i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
        put(words[i], values[i]);
    put(0x175, view.y - 4);
    put(0x177, view.x - 4);
    put(0x179, view.y + 4);
    put(0x17b, view.x + 4);
    w2c_bridgePutPoint(scn, 0x17d, view);
    memcpy(scn + 0x153b, game->diplomacy, 64);
    for (int s = 0; s < 8; ++s)
        for (int o = 0; o < 8; ++o)
            for (int k = 0; k < 5; ++k)
                put(0x1163 + 2u * (unsigned)(40 * s + 5 * o + k), game->combat.losses[s][o][k]);
}

/* The scenario segment as the original keeps it: the loaded bytes (the live code still reads and writes the
 * unit grades at +0x60b in place) with every field the live structures hold written back. */
static void snapshot(void)
{
    memcpy(scn, game->scenario, sizeof(scn));
    put_cities();
    put_sites_and_items();
    put_sides();
    for (int i = 0; i < ARMY_SLOTS; ++i)
        w2c_bridgeArmyOut(&game->armies[i], army_rows + (size_t)i * ARMY_BYTES);
}

static W2cLockstepField fields[] = {
    {"scenario", scn, sizeof(scn), "scn", 0},
    {"armies", army_rows, sizeof(army_rows), "army", 0},
    {"ai", NULL, 8 * AI_BYTES, "ai", 0},
    {"tiles", NULL, 2 * W2C_GAME_CELLS, "tiles", 0},
    {"visibility", NULL, W2C_GAME_CELLS, "seen", 0},
    {"explored", NULL, W2C_GAME_CELLS, "fog", 0},
    {"neighbours", NULL, 600, "graph", 0},
    {"neighbour_costs", NULL, 600, "graph", 600},
    {"income", NULL, 16, "income", 0},
    {"upkeep", NULL, 16, "upkeep", 0},
    {"cities_owned", NULL, 16, "owned", 0},
    {"rng", NULL, 4, "rng", 0},
    {NULL, NULL, 0, NULL, 0}
};

/* prefix: the scenario files without extension (ERYTHEA\ERYTHEA); army_path: TERRAIN0\ARMYTYPE.DAT beside
 * CARDS. fill and army_fill (one 22-byte record, or NULL): what the comparison's original side held in the
 * eight 1,068-byte computer records and the free army slots before setup. The original keeps some bits of a
 * free slot when it reuses it (allocateArmy keeps vector bit 0 and the high order bits), so both sides start
 * from the same bytes. NULL when a file or the scenario is unusable. */
const W2cLockstepField *w2c_lockstep_open(const char *prefix, const char *army_path, uint16_t seed, int human_seats,
                                          int fill, const uint8_t *army_fill)
{
    if (opened || human_seats < 0 || human_seats > 8)
        return NULL;
    opened = 1;
    humans = human_seats;
    w2c_srand(&game->random_state, seed);
    game->service = service;
    game->notify = NULL;
    if (!w2c_lockstepAllocate() || !w2c_lockstepReadFile(army_path, game->types, sizeof(game->types)) ||
        !w2c_lockstepReadScenarioFile(prefix, ".SCN", game->scenario, sizeof(game->scenario)) ||
        !w2c_lockstepReadScenarioFile(prefix, ".MAP", game->tiles, W2C_GAME_CELLS * sizeof(*game->tiles)) ||
        !w2c_lockstepReadScenarioFile(prefix, ".RD", game->overlay, W2C_GAME_CELLS * sizeof(*game->overlay)) ||
        !w2c_lockstepReadItems(prefix))
        return NULL;
    memset(game->computer.player, fill, sizeof(game->computer.player));
    for (int i = 0; army_fill && i < ARMY_SLOTS; ++i)
        w2c_bridgeArmyIn(&game->armies[i], army_fill);
    if (!w2c_lockstepConnect(W2C_CLASSIC_102, 0, 0, army_path))
        return NULL;
    const void *data[] = {game->computer.player, game->tiles, game->overlay, game->new_world.explored,
                          game->new_world.neighbour, game->new_world.cost, game->turn.economy.income,
                          game->turn.economy.upkeep, game->turn.cities_owned, &game->random_state};
    for (int i = 0; i < (int)(sizeof(data) / sizeof(data[0])); ++i)
        fields[2 + i].data = data[i];
    snapshot();
    return fields;
}

/* One side-turn: a computer side's turn up to the next side's start, or a human seat's pass (End Turn) and
 * the turn after it. 0 next side ready, 1 a computer battle is parked for the combat screen (the live
 * w2c_turnLoop returns before the side ends), 2 the game is over, -1 not open. */
int w2c_lockstep_step(void)
{
    W2cTurn *t = &game->turn;
    if (!opened || !t->world)
        return -1;
    if (t->game_over && t->stop_flag)
        return 2;
    t->stop_after_computer = 1;
    if (human_open)
        w2c_endTurn(t);
    else
        w2c_turnLoop(t);
    human_open = t->levels[game->rules.current_side] != 1 && !game->computer.encounter_result;
    snapshot();
    return game->computer.encounter_result ? 1 : (t->game_over && t->stop_flag) ? 2 : 0;
}
