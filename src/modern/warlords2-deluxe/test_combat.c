#include "combat.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Combat check failed on line %d\n", __LINE__); return 1; } } while (0)

static W2DArmyMap map;
static W2DArmyOrders orders;
static W2DBattle battle;
static W2DFieldRoster roster;
static W2DArmy armies[2];
static uint8_t tiles[2u * W2D_MAP_WIDTH * W2D_MAP_HEIGHT];

int main(void)
{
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
