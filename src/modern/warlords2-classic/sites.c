#include "sites.h"
#include "combat.h"
#include "computer.h"
#include "hero_inventory.h"
#include "recruitment.h"

int16_t w2c_itemReserved(const W2cItem *item)
{
    return item->power == 6 || item->power == 5 || (item->power == 2 && item->amount > 1) || item->power == 8;
}

static int16_t selected_site(const W2cTurn *turn)
{
    const W2cArmyWorld *world = turn->world;
    const W2cSelection *s = world->selection;
    const W2cSelectedArmy *leader = s->leader;
    if (!leader || leader->movement_points <= 0 || leader->owner != s->movement->search->current_side)
        return -1;
    W2cPoint p = leader->position;
    if (p.x < 0 || p.x >= W2C_MAP_WIDTH || p.y < 0 || p.y >= W2C_MAP_HEIGHT)
        return -1;
    uint16_t tile = world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
    if (s->movement->map.classes[(uint8_t)tile] != 11 || (turn->selected_hero && (tile & 0x4000)))
        return -1;
    return w2c_siteAt(world, p);
}

int16_t w2c_selectedTemple(const W2cTurn *turn)
{
    int16_t site = selected_site(turn);
    return site >= 0 && turn->world->sites[site].type == 1 ? site : -1;
}

int16_t w2c_selectedRuin(const W2cTurn *turn)
{
    if (!turn->selected_hero)
        return -1;
    int16_t site = selected_site(turn);
    if (site < 0)
        return -1;
    int type = turn->world->sites[site].type;
    return type == 1 || type == 3 ? -1 : site;
}

void w2c_createAllyArmy(W2cTurn *turn, int type, W2cPoint p)
{
    W2cArmyWorld *world = turn->world;
    int side = world->selection->movement->search->current_side;
    if (!turn->computer->unit_records)
        return;
    uint8_t record[W2C_TYPE_BYTES] = {0};
    w2c_armytypeLookup(turn->computer->unit_records, (int16_t)type, record);
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (p.x >= 0 && p.x < W2C_MAP_WIDTH && p.y >= 0 && p.y < W2C_MAP_HEIGHT) {
            int16_t count;
            w2c_armiesAtTile(world, p, &count);
            uint16_t *tile = &world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
            if (count < 8 && (count == 0 || ((*tile >> 8) & 15) == side)) {
                W2cSelectedArmy *army = w2c_allocateArmy(turn);
                if (!army)
                    return;
                army->position = p;
                army->type = (uint8_t)type;
                army->base_movement = army->movement_points = (int8_t)record[28];
                army->strength = (int8_t)record[22];
                army->home_city = army->experience = army->upkeep = 0;
                *tile = (*tile & 0xf0ffU) | (uint16_t)(side << 8) | 0x1000U;
                return;
            }
        }
        p.x += w2c_dice(turn->computer->random, 1, 3, -2);
        p.y += w2c_dice(turn->computer->random, 1, 3, -2);
    }
}

static int w2c_guardianKillsHero(W2cTurn *turn, int guardian, int hero_index)
{
    W2cArmyWorld *world = turn->world;
    W2cSelectedArmy *hero = &world->armies[hero_index];
    int support = 0;
    for (int i = 0; i < world->army_count; ++i) {
        W2cPoint p = world->armies[i].position;
        support += p.x == hero->position.x && p.y == hero->position.y;
    }
    int strength = hero->strength + w2c_heroBattleItems(turn, hero_index);
    int threshold = 90 + 3 * support + 5 * (strength - turn->ruins->guardian_strength[guardian]);
    return w2c_dice(turn->computer->random, 1, 100, 0) > threshold;
}

static void lose_ruin_hero(W2cTurn *turn, W2cCombat *combat, int side, int hero_index)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *s = world->selection;
    W2cSelectedArmy *hero = &world->armies[hero_index];
    w2c_recordBattleHistory(turn, side, 1, -2, 0, combat->heroes->name[hero->experience]);
    int16_t *losses = combat->losses[side][side];
    losses[2] = (int16_t)(uint16_t)(losses[2] + 1U);
    w2c_listHeroInventory(turn, hero_index, 0);
    for (int i = 0; i < turn->economy.carried_count; ++i)
        if (turn->economy.carried[i] < 8)
            losses[4] = (int16_t)(uint16_t)(losses[4] + 1U);
    w2c_dropDeadHeroItems(turn, hero_index, hero->position);
    w2c_releaseArmy(hero);
    turn->selected_hero = NULL;
    if (s->leader == hero)
        s->leader = NULL;
    world->group_count = 0;
    for (int i = 0; i < 8; ++i) {
        if (s->armies[i] == hero)
            s->armies[i] = NULL;
        if (s->armies[i]) {
            ++world->group_count;
            if (!s->leader)
                s->leader = s->armies[i];
        }
    }
    s->multiple = world->group_count > 1;
    w2c_refreshMapOwners(world);
}

W2cRuinResult w2c_searchRuin(W2cTurn *turn, int16_t *reward)
{
    int16_t index = w2c_selectedRuin(turn);
    W2cArmyWorld *world = turn->world;
    W2cRuinState *ruins = turn->ruins;
    if (index < 0 || !turn->computer || !ruins)
        return W2C_RUIN_NONE;
    W2cCombat *combat = turn->computer->combat;
    W2cRandom *random = turn->computer->random;
    W2cSelectedArmy *hero = turn->selected_hero;
    if (!combat || !combat->heroes || !random || hero->experience < 0 || hero->experience >= 40)
        return W2C_RUIN_NONE;
    W2cSite *site = &world->sites[index];
    W2cPoint p = site->position;
    uint16_t *tile = &world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
    int hero_index = (int)(hero - world->armies);
    const W2cSearch *search = world->selection->movement->search;
    int side = search->current_side;
    const char *name = combat->heroes->name[hero->experience];
    int guardian = ruins->guards[index];
    w2c_addHeroExperience(combat->heroes, hero, 3);
    if (site->type != 5 && guardian > 0 && guardian < 10) {
        if (w2c_guardianKillsHero(turn, guardian, hero_index)) {
            lose_ruin_hero(turn, combat, side, hero_index);
            return W2C_RUIN_HERO_LOST;
        }
        ruins->guards[index] = 0;
    }
    switch (site->type) {
    case 2: {
        *reward = ruins->contents[index];
        if (*reward >= 22 || !turn->economy.items)
            return W2C_RUIN_EMPTY;
        W2cItem *item = &turn->economy.items[*reward];
        item->location = search->computer_turn ? 3 : 1;
        item->carrier = search->computer_turn ? (int16_t)hero_index : 0;
        item->x = search->computer_turn ? 0 : p.x;
        item->y = search->computer_turn ? 0 : p.y;
        site->type = 0;
        *tile |= 0x4000;
        w2c_recordBattleHistory(turn, side, 6, *reward, 0, name);
        return W2C_RUIN_ITEM;
    }
    case 4:
        *reward = site->rich ? w2c_dice(random, 3, 1000, 1000) : w2c_dice(random, 3, 500, 500);
        turn->gold[side] = (int16_t)(uint16_t)((uint16_t)turn->gold[side] + *reward);
        *tile |= 0x4000;
        w2c_recordBattleHistory(turn, side, 6, 102, 0, name);
        return W2C_RUIN_GOLD;
    case 5:
        *reward = w2c_dice(random, 1, 2, 0) + (site->rich ? 2 : 0);
        *tile |= 0x4000;
        for (int i = 0; i < *reward; ++i)
            w2c_createAllyArmy(turn, guardian, p);
        w2c_recordBattleHistory(turn, side, 6, 100, 0, name);
        return W2C_RUIN_ALLIES;
    default:
        return W2C_RUIN_EMPTY;
    }
}

W2cRuinResult w2c_visitRuinAfterMarch(W2cTurn *turn, int16_t *reward)
{
    W2cSelectedArmy *hero = turn->selected_hero;
    if (!hero)
        return W2C_RUIN_NONE;
    W2cSelection *selection = turn->world->selection;
    W2cSelectedArmy *leader = selection->leader;
    selection->leader = hero;
    W2cRuinResult result = w2c_searchRuin(turn, reward);
    if (result == W2C_RUIN_NONE) {
        selection->leader = leader;
        return result;
    }
    if (result != W2C_RUIN_HERO_LOST) {
        for (int i = 0; i < 8; ++i)
            if (selection->armies[i])
                selection->armies[i]->flags &= (UINT16_MAX ^ 64u);
    }
    if (result == W2C_RUIN_ALLIES && selection->movement->search->hidden_map)
        w2c_followRuinAllies(turn, hero->position);
    return result;
}

int16_t w2c_blessArmiesAtTemple(W2cTurn *turn, int16_t site)
{
    const W2cArmyWorld *world = turn->world;
    if (site < 0 || site >= world->site_count || world->sites[site].type != 1)
        return 0;
    unsigned temple = 0;
    for (int i = 0; i < site; ++i)
        temple += world->sites[i].type == 1;
    if (temple >= 4)
        return 0;
    uint16_t flag = (uint16_t)(2u << temple);
    W2cCombat *combat = turn->computer ? turn->computer->combat : 0;
    const W2cSelection *s = world->selection;
    int16_t blessed = 0;
    for (int i = 0; i < (s->multiple ? 8 : 1); ++i) {
        W2cSelectedArmy *army = s->multiple ? s->armies[i] : s->leader;
        if (!army || (army->flags & flag))
            continue;
        w2c_addArmyStrength(army, 1);
        army->flags |= flag;
        if (combat && combat->heroes)
            w2c_addHeroExperience(combat->heroes, army, 1);
        ++blessed;
    }
    return blessed;
}
