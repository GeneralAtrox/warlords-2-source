#include "victory.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr)                                                                                    \
    do {                                                                                               \
        if (!(expr)) {                                                                                 \
            fprintf(stderr, "Conquest failed at line %d\n", __LINE__);                                 \
            return 1;                                                                                  \
        }                                                                                              \
    } while (0)

static W2DVictory victory;
static W2DAssaultState state;
static W2DArmyMap map;
static W2DCityRecord cities[2];
static W2DCity projection[2];
static W2DArmy garrison;
static uint8_t tiles[2u * W2D_MAP_WIDTH * W2D_MAP_HEIGHT];
static int16_t costs[29], levels[8];
static uint32_t seed;
static int16_t command, rolled_penalty;

static void service(void *context, W2DVictoryEvent event, int16_t a, int16_t b)
{
    (void)context;
    if (event == W2D_VICTORY_COMMAND) {
        command = a;
        rolled_penalty = b;
    }
}

static void reset(void)
{
    uint8_t *city = cities[0].bytes;
    memset(&victory, 0, sizeof(victory));
    memset(&state, 0, sizeof(state));
    memset(cities, 0, sizeof(cities));
    state.cities = cities;
    state.movement_cities = projection;
    state.city_count = 2;
    city[0] = 4;
    city[2] = 3;
    projection[0].position.x = 4;
    projection[0].position.y = 3;
    projection[0].owner = city[0x15] = 3;
    city[0x2f] = 2;
    city[0x2c] = 2;
    city[0x2d] = 1;
    for (int i = 0; i < 4; ++i)
        city[0x16 + i] = (uint8_t)i;
    costs[0] = 10;
    costs[1] = 11;
    costs[2] = -15;
    costs[3] = 17;
    cities[1].bytes[0x31] = 1;
    cities[1].bytes[0x33] = 4;
    cities[1].bytes[0x35] = 3;
    cities[1].bytes[0x2d] = 1;
    cities[1].bytes[0x2c] = 2;
    map.armies = &garrison;
    map.army_count = 1;
    map.tiles = tiles;
    garrison.position = projection[0].position;
    garrison.owner = 3;
    seed = 41;
    state.gold[3] = 29985;
    victory.seed = &seed;
    victory.game = &state;
    victory.map = &map;
    victory.unit_costs = costs;
    victory.player_levels = levels;
    victory.show_ui = 1;
    victory.event = service;
    command = rolled_penalty = 0;
}

int main(void)
{
    uint32_t next;
    int16_t penalty;
    int at = 2 * (3 * W2D_MAP_WIDTH + 4);
    reset();
    CHECK(w2d_beginConquest(&victory, 3, 15, 0) == W2D_OCCUPY);
    CHECK(victory.previous_owner == 3 && w2d_victoryLegal(&victory) == 7);
    CHECK(w2d_victoryEvent(&victory, 5, 13) == 1);
    CHECK(victory.panel.mode == 2 && victory.panel.x == 4 && victory.panel.y == 3);
    CHECK(victory.panel.selected_slot == 2 && victory.active == 0 && seed == 41);
    CHECK(w2d_countCityProduction(cities) == 4 && garrison.owner == 3);

    reset();
    w2d_beginConquest(&victory, 3, 2, 0);
    next = seed;
    penalty = w2d_xDice(&next, 1, 5, 0);
    CHECK(w2d_findPillageAmount(&victory, 0) == 8 && w2d_findSackAmount(&victory, 0) == 20);
    CHECK(w2d_victoryEvent(&victory, 5, 'p') == 1);
    CHECK(command == 0x52 && rolled_penalty == penalty && victory.penalties[3] == penalty &&
          seed == next);
    CHECK(cities[0].bytes[0x19] == 255 && cities[0].bytes[0x14] == 2);
    CHECK(victory.loss.count == 1 && victory.loss.types[0] == 3 && state.gold[3] == 29993);

    reset();
    w2d_beginConquest(&victory, 3, 2, 0);
    next = seed;
    penalty = w2d_xDice(&next, 1, 10, 0) + 5;
    CHECK(w2d_victoryEvent(&victory, 9, 3) == 1);
    CHECK(rolled_penalty == penalty && command == 0x51 && seed == next);
    CHECK(w2d_countCityProduction(cities) == 1 && cities[0].bytes[0x14] == 1);
    CHECK(victory.loss.total == 20 && victory.loss.count == 3 && state.gold[3] == 30000);
    CHECK(cities[0].bytes[0x16] == 0 && victory.loss.types[2] == 3);

    reset();
    tiles[at + 1] = 0x33;
    victory.quest_hero = 1;
    victory.quest_type = 5;
    CHECK(w2d_beginConquest(&victory, 3, 2, 0) == W2D_RAZE);
    next = seed;
    penalty = w2d_xDice(&next, 1, 15, 0) + 10;
    CHECK(w2d_victoryEvent(&victory, 5, 13) == 1);
    CHECK(rolled_penalty == penalty && command == 0x53 && seed == next);
    CHECK(projection[0].owner == 15 && cities[0].bytes[0x15] == 15 && cities[0].bytes[0x2f] == 15);
    CHECK(tiles[at] == 0xa6 && tiles[at + 1] == 0x33 && tiles[at + 2 * W2D_MAP_WIDTH + 2] == 0xb7);
    CHECK(cities[1].bytes[0x31] == 0 && cities[1].bytes[0x33] == 0 && cities[1].bytes[0x35] == 0);
    CHECK(cities[1].bytes[0x2d] == 0 && cities[1].bytes[0x2c] == 255);
    CHECK(garrison.position.x == 4 && garrison.position.y == 3 && garrison.owner == 3);

    reset();
    memset(cities[0].bytes + 0x16, 255, 4);
    victory.quest_hero = 1;
    victory.quest_type = 6;
    CHECK(w2d_beginConquest(&victory, 3, 2, 0) == W2D_OCCUPY);
    CHECK(w2d_victoryLegal(&victory) == 1);
    CHECK(!w2d_victoryEvent(&victory, 5, 241) && victory.active == 1);
    CHECK(w2d_victoryEvent(&victory, 5, 'P') && victory.loss.count == 0);
    return 0;
}
