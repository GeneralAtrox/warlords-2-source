#include "combat.h"
#include "computer_site.h"
#include "saved_player.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Combat check failed on line %d\n", __LINE__); return 1; } } while (0)

static W2DArmyMap map;
static W2DArmyOrders orders;
static W2DBattle battle;
static W2DFieldRoster roster;
static W2DArmy armies[2];
static uint8_t tiles[2u * W2D_MAP_WIDTH * W2D_MAP_HEIGHT];

static int check_unlight_tower_guardian(void)
{
    static W2DSavedCitySession session;
    static W2DSavedPlayer player;
    static uint8_t state[12003];
    static int8_t tile_classes[256];
    W2DArmy hero = {0};
    unsigned cell = 29u * W2D_MAP_WIDTH + 19u;
    uint8_t *ruin = state + 0x811 + 6 * 31;
    session.player = &player;
    session.production.world = &session.world;
    session.world.game = &session.game;
    session.world.map = &session.map;
    session.world.side = 1;
    session.map.tiles = tiles;
    session.map.armies = &hero;
    session.map.army_count = 1;
    player.state = state;
    player.finder.table.tile_classes = tile_classes;
    player.seed = UINT32_C(3033866870);
    hero.position.x = 19;
    hero.position.y = 29;
    hero.type = 28;
    hero.owner = 1;
    hero.movement = 16;
    hero.bytes8to11[0] = 5;
    ruin[24] = 2;
    ruin[25] = 11;
    ruin[26] = 2;
    state[0x1007 + 2 * ruin[26]] = 7;
    tiles[2 * cell + 1] = 0x11;
    CHECK(w2d_searchItemSite(&session, 0, 6));
    CHECK(hero.owner == -1 && hero.position.x == -1 && hero.position.y == -1);
    CHECK(player.seed == UINT32_C(4095481455));
    CHECK(ruin[24] == 2 && ruin[26] == 2 && tiles[2 * cell + 1] == 15);
    CHECK(state[0x1167 + 0x5a] == 1 && state[0xce9 + 29 * 11 + 22] == 0);
    return 0;
}

int main(void)
{
    CHECK(check_unlight_tower_guardian() == 0);
    uint32_t seed;
    w2d_srand(&seed, 1);
    CHECK(w2d_rand(&seed) == 346);
    CHECK(seed == UINT32_C(0x015a4e36));
    /* The extended-precision division rounds the exact roll below six. */
    seed = UINT32_C(0x15c3ebe3);
    CHECK(w2d_xDice(&seed, 1, 0, -8) == -8);
    CHECK(seed == UINT32_C(0x15c3ebe3));
    CHECK(w2d_xDice(&seed, 1, 151, 0) == 5);
    W2DCity cities[2] = { {{3,4},1}, {{4,5},2} };
    CHECK(w2d_getCityAt(cities, 2, 4, 5) == 0);
    CHECK(w2d_getCityAt(cities, 2, 5, 6) == 1);
    CHECK(w2d_getCityAt(cities, 2, 6, 6) == -1);
    map.tiles = tiles;
    map.armies = armies;
    orders.map = &map;
    orders.encounter.x = 1;
    battle.attackers.count = battle.defenders.count = 1;
    battle.attackers.alive[0] = battle.defenders.alive[0] = 1;
    battle.attackers.strength[0] = 20;
    battle.defenders.strength[0] = 1;
    battle.seed = UINT32_C(1);
    roster.attackers[0] = &armies[0];
    roster.defenders[0] = &armies[1];
    roster.attacker_side = 3;
    CHECK(w2d_resolveFieldEncounter(&orders, 5, &battle, &roster) == -1);
    roster.tile_class = 10;
    CHECK(w2d_resolveFieldEncounter(&orders, 3, &battle, &roster) == -1);
    roster.tile_class = 0;
    armies[0].type = 28;
    CHECK(w2d_resolveFieldEncounter(&orders, 3, &battle, &roster) == -1);
    CHECK(battle.seed == 1 && battle.casualties == 0 && map.selected == NULL);
    armies[0].type = 2;
    armies[0].owner = 3;
    armies[1].type = 1;
    armies[1].owner = 2;
    tiles[3] = roster.original_flags = 0xb2;
    CHECK(w2d_resolveFieldEncounter(&orders, 3, &battle, &roster) == 1);
    CHECK(orders.group_count == 1 && map.group[0] == &armies[0] && map.selected == &armies[0]);
    CHECK(armies[1].position.x == -1 && armies[1].owner == -1 && armies[1].bytes14to17[2] == 255);
    CHECK(tiles[3] == 0x93 && battle.casualties == 1 && battle.losses[0] == 0);
    return 0;
}
