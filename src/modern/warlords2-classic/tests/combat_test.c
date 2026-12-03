#include "city_conquest.h"
#include "combat.h"
#include <stdio.h>
#include <string.h>

static void load_roster(W2cFighter *fighters, int count, const int8_t *strengths)
{
    for (int i = 0; i < count; ++i) {
        fighters[i].strength = strengths[i];
        fighters[i].alive = 1;
        fighters[i].wounds = (int8_t)(i % 3 != 2);
    }
}

static int conquest(void)
{
    static W2cTurn turn;
    static W2cComputer ai;
    static W2cCombat combat;
    static W2cArmyWorld world;
    static W2cSelection selection;
    static W2cMovement movement;
    static W2cSearch search;
    static W2cCity cities[1];
    static W2cCityProduction production[1];
    static uint8_t defence[1], records[W2C_UNIT_TYPES * W2C_TYPE_BYTES];
    W2cRandom random;
    w2c_srand(&random, 22);
    turn.computer = &ai;
    turn.world = &world;
    turn.production = production;
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &search;
    search.edition = W2C_CLASSIC_111;
    ai.combat = &combat;
    ai.random = &random;
    ai.city_defence = defence;
    ai.unit_records = records;
    combat.cities = cities;
    combat.capture_pending = 1;
    turn.gold[0] = 29999;
    for (int i = 0; i < W2C_UNIT_TYPES; ++i) {
        records[i * W2C_TYPE_BYTES] = (uint8_t)i;
        records[i * W2C_TYPE_BYTES + 30] = (uint8_t)(i * 10);
    }
    for (int i = 0; i < 4; ++i)
        production[0].units[i] = (int8_t)i;
    if (w2c_finishConquest(&turn, 0, W2C_RAZE) || !combat.capture_pending ||
        w2c_cityPillageValue(&turn, 0) != 15 || w2c_citySackValue(&turn, 0) != 30)
        return 0;
    if (!w2c_finishConquest(&turn, 0, W2C_SACK) || turn.gold[0] != 30000 || combat.capture_pending ||
        production[0].units[0] != 0 || production[0].units[1] != -1 || production[0].units[3] != -1 ||
        defence[0] != 1 || turn.diplomacy_score[0] < 6 || turn.diplomacy_score[0] > 15)
        return 0;
    return !w2c_finishConquest(&turn, 0, W2C_SACK);
}

static int field_formation(void)
{
    static W2cCombat combat;
    static W2cComputer computer;
    static W2cTurn turn;
    static W2cSearch rules;
    static W2cMovement movement;
    static W2cSelection selection;
    static W2cArmyWorld world;
    static W2cSelectedArmy units[4];
    static W2cHeroBattleRecords heroes;
    static W2cItem items[22];
    static int8_t grades[9 * W2C_UNIT_TYPES];
    static uint8_t classes[256], records[W2C_UNIT_TYPES * W2C_TYPE_BYTES];
    uint16_t tiles[] = {0x1200, 0x1400, 0x1400};
    W2cBattle battle;
    combat.strength_bonus_limit = 9;
    computer.combat = &combat;
    computer.unit_records = records;
    turn.world = &world;
    turn.computer = &computer;
    selection.movement = &movement;
    movement.map.tiles = tiles;
    movement.map.classes = classes;
    movement.search = &rules;
    world.selection = &selection;
    world.armies = units;
    world.army_count = 4;
    world.strength = grades;
    world.tiles = tiles;
    world.encounter.x = 1;
    selection.armies[0] = selection.leader = &units[0];
    rules.current_side = 2;
    for (int i = 0; i < 4; ++i) {
        records[i * W2C_TYPE_BYTES] = (uint8_t)i;
        units[i].type = (uint8_t)i;
        units[i].strength = 5;
        units[i].owner = i == 0 ? 2 : 4;
        units[i].position.x = i == 0 ? 0 : i == 3 ? 2 : 1;
    }
    grades[4 * W2C_UNIT_TYPES + 2] = 1;
    records[W2C_TYPE_BYTES + 52] = 4;
    for (int edition = 0; edition < 3; ++edition) {
        rules.edition = edition;
        if (!w2c_prepareLandBattle(&turn, &battle, -1) || battle.attacker_count != 1 ||
            battle.defender_count != 2 || battle.defenders[0].index != 1 || battle.defenders[1].index != 2 ||
            battle.defenders[1].strength != (edition == W2C_CLASSIC_102 ? 5 : 6))
            return 0;
    }
    records[52] = 1;
    if (!w2c_prepareLandBattle(&turn, &battle, -1) || battle.defenders[0].strength != 5)
        return 0;
    units[1].type = 28;
    if (w2c_prepareLandBattle(&turn, &battle, -1))
        return 0;
    units[1].type = 1;
    units[0].type = 28;
    records[28 * W2C_TYPE_BYTES] = 28;
    combat.heroes = &heroes;
    turn.economy.items = items;
    items[2].location = items[8].location = items[18].location = 3;
    items[2].power = 8;
    items[8].power = 2;
    items[8].amount = 3;
    items[18].power = 1;
    items[18].amount = 2;
    if (!w2c_prepareLandBattle(&turn, &battle, -1) || battle.attackers[0].strength != 13)
        return 0;
    records[W2C_TYPE_BYTES + 52] = 2;
    if (!w2c_prepareLandBattle(&turn, &battle, -1) || battle.attackers[0].strength != 7)
        return 0;
    heroes.advancement[0] = (59u << 2) | 1u;
    w2c_addHeroExperience(&heroes, &units[0], 2);
    if (heroes.advancement[0] != ((60u << 2) | 1u))
        return 0;
    units[0].type = 0;
    units[1].type = 28;
    items[2].carrier = items[8].carrier = items[18].carrier = 1;
    if (!w2c_prepareLandBattle(&turn, &battle, -1) || battle.defenders[0].type != 28 ||
        battle.defenders[0].strength != 13 || battle.defenders[1].strength != 11)
        return 0;
    W2cCity city = {{1, 0}, 4};
    uint8_t fort = 3;
    combat.cities = &city;
    rules.cities = &city;
    rules.city_count = 1;
    computer.city_defence = &fort;
    units[1].type = 1;
    classes[0] = 10;
    records[52] = 0;
    if (!w2c_prepareCityBattle(&turn, &battle, 0) || battle.defender_count != 3 ||
        battle.defenders[0].strength != 8)
        return 0;
    units[1].type = 28;
    if (!w2c_prepareCityBattle(&turn, &battle, 0) || battle.defender_count != 3 ||
        (battle.defenders[0].type != 28 && battle.defenders[1].type != 28 && battle.defenders[2].type != 28))
        return 0;
    combat.heroes = NULL;
    if (w2c_prepareCityBattle(&turn, &battle, 0))
        return 0;
    combat.heroes = &heroes;
    city.owner = 2;
    return !w2c_prepareCityBattle(&turn, &battle, 0);
}

int main(void)
{
    static const uint8_t deaths[] = {0, 0, 1, 0, 1, 1, 0, 0};
    static const int8_t attack[] = {2, 5, 1, 6}, defend[] = {4, 1, 1, 6, 3};
    W2cBattle battle = {0};
    W2cRandom random;
    w2c_srand(&random, 1);
    if (!w2c_resolveBattle(&battle, &random, 0, 0) || !battle.empty_battle || battle.death_count)
        return 1;
    battle.attacker_count = 4;
    battle.defender_count = 5;
    load_roster(battle.attackers, 4, attack);
    load_roster(battle.defenders, 5, defend);
    if (!w2c_resolveBattle(&battle, &random, 0, 0) || battle.death_count != 8 ||
        memcmp(battle.death_order, deaths, sizeof(deaths)) || !battle.attackers[3].alive ||
        battle.attackers[3].wounds != 0 || random.state != 0x9b3a5affUL)
        return 1;
    static const int8_t heroes[] = {1, 6}, garrison[] = {3, 5, 2};
    memset(&battle, 0, sizeof(battle));
    battle.attacker_count = 2;
    battle.defender_count = 3;
    load_roster(battle.attackers, 2, heroes);
    load_roster(battle.defenders, 3, garrison);
    battle.attackers[0].type = 28;
    w2c_srand(&random, 65535);
    if (!w2c_resolveBattle(&battle, &random, 1, 1) || battle.death_count != 3 ||
        battle.attackers[0].wounds != 1 || random.state != 0x80d48a45UL)
        return 1;
    if (!conquest() || !field_formation())
        return 1;
    puts("Classic battle results, casualties, conquest, tutorial protection and RNG "
         "matched.");
    return 0;
}
