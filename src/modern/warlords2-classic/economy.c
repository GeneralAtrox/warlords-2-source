#include "economy.h"
#include "hero_inventory.h"
#include "production.h"
#include "search.h"
#include <string.h>

int16_t w2c_awardGold(int16_t edition, int16_t balance, int16_t amount)
{
    int32_t total = (int32_t)balance + amount;
    if (edition == W2C_CLASSIC_111 && total > 30000)
        total = 30000;
    return (int16_t)(uint16_t)total;
}

static void append_item(W2cEconomy *economy, int16_t index)
{
    int slot = economy->carried_count++;
    const W2cItem *item = &economy->items[index];
    economy->carried[slot] = index;
    size_t len = 0;
    while (len < sizeof(item->name) && item->name[len])
        ++len;
    memcpy(economy->carried_names[slot], item->name, len);
    economy->carried_names[slot][len] = '\0';
}

/* 1.02 796c:03d9 (list_carried_items). Mode 0 clears the list; 2 lists the items the army carries (its index
   found scanning down from the army count, -1 when it is not an army); 3 the items lying at `at`; 6 the carried
   items then those lying at the army's tile. Modes 1, 4, 5 and any other leave the list empty; mode 7 (card texts
   read from files) is not used by the game's item code. */
void w2c_listHeroInventory(W2cTurn *turn, int mode, W2cPoint at, const W2cSelectedArmy *army)
{
    W2cEconomy *economy = &turn->economy;
    int hero = -1;
    economy->carried_count = 0;
    if (!economy->items || (mode != 0 && mode != 2 && mode != 3 && mode != 6))
        return;
    if (mode == 0) {
        memset(economy->carried, 0, sizeof(economy->carried));
        for (int i = 0; i < 30; ++i)
            economy->carried_names[i][0] = '\0';
        return;
    }
    if (mode != 3) {
        for (int i = turn->world->army_count; i-- > 0;)
            if (&turn->world->armies[i] == army) {
                hero = i;
                break;
            }
        if (mode == 6)
            at = army->position;
        for (int16_t i = 0; i < 22; ++i)
            if (economy->items[i].location == 3 && economy->items[i].carrier == hero)
                append_item(economy, i);
    }
    if (mode != 2)
        for (int16_t i = 0; i < 22; ++i)
            if (economy->items[i].location == 1 && economy->items[i].x == at.x && economy->items[i].y == at.y)
                append_item(economy, i);
}

void w2c_listHeroItems(W2cTurn *turn, int hero, int include_ground)
{
    W2cPoint none = {0, 0};
    turn->economy.carried_count = 0;
    if (hero >= 0 && hero < turn->world->army_count)
        w2c_listHeroInventory(turn, include_ground ? 6 : 2, none, &turn->world->armies[hero]);
}

static int16_t count_hero_items(W2cTurn *turn, int16_t hero, int power)
{
    W2cEconomy *economy = &turn->economy;
    w2c_listHeroItems(turn, hero, 0);
    int16_t count = 0;
    for (int i = 0; i < economy->carried_count; ++i)
        count += economy->items[economy->carried[i]].power == power;
    return count;
}

int16_t w2c_heroDoubleMoveItems(W2cTurn *turn, int16_t hero)
{
    return count_hero_items(turn, hero, 6);
}

int16_t w2c_heroFlightItems(W2cTurn *turn, int16_t hero)
{
    return count_hero_items(turn, hero, 5);
}

int16_t w2c_sideGoldPerCity(W2cTurn *turn, int16_t player)
{
    W2cEconomy *economy = &turn->economy;
    int16_t gold = 0;
    for (int i = turn->world->army_count; i-- > 0;) {
        const W2cSelectedArmy *army = &turn->world->armies[i];
        if (army->owner != player || army->type != 28)
            continue;
        w2c_listHeroItems(turn, i, 0);
        for (int j = 0; j < economy->carried_count; ++j) {
            const W2cItem *item = &economy->items[economy->carried[j]];
            if (item->power == 7)
                gold += item->amount;
        }
    }
    return gold;
}

void w2c_recalcIncome(W2cTurn *turn)
{
    const W2cSearch *map = turn->world->selection->movement->search;
    int16_t *income = turn->economy.income;
    memset(income, 0, sizeof(turn->economy.income));
    if (turn->production) {
        for (int i = 0; i < map->city_count; ++i) {
            uint8_t owner = map->cities[i].owner;
            if (owner < 8)
                income[owner] = (int16_t)((uint16_t)income[owner] + (uint16_t)turn->production[i].income);
        }
    }
    for (int i = 0; i < 8; ++i)
        income[i] = (int16_t)((uint16_t)income[i] + (uint32_t)(uint16_t)turn->cities_owned[i] *
                                                        (uint16_t)w2c_sideGoldPerCity(turn, (int16_t)i));
}

void w2c_computeUpkeep(W2cTurn *turn)
{
    int16_t *upkeep = turn->economy.upkeep;
    memset(upkeep, 0, sizeof(turn->economy.upkeep));
    for (int i = turn->world->army_count; i-- > 0;) {
        const W2cSelectedArmy *army = &turn->world->armies[i];
        if (army->owner >= 8 || army->position.x < 0 || army->position.y < 0)
            continue;
        int16_t cost = army->upkeep;
        if ((army->flags & 0x1000) && cost < 5)
            cost = 4;
        upkeep[army->owner] = (int16_t)((uint16_t)upkeep[army->owner] + (uint16_t)cost);
    }
}

void w2c_applyIncome(W2cTurn *turn)
{
    const W2cSearch *rules = turn->world->selection->movement->search;
    int side = rules->current_side;
    w2c_recalcIncome(turn);
    w2c_computeUpkeep(turn);
    int16_t net = (int16_t)((uint16_t)turn->economy.income[side] - (uint16_t)turn->economy.upkeep[side]);
    int32_t balance = (int32_t)turn->gold[side] + net;
    if (rules->edition == W2C_CLASSIC_111) {
        if (balance > 30000)
            balance = 30000;
    } else {
        balance = (int16_t)(uint16_t)balance;
    }
    turn->gold[side] = balance > 0 ? (int16_t)balance : 0;
}
