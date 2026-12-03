#include "quests.h"
#include "combat.h"
#include "computer.h"
#include "production.h"
#include "sites.h"
#include <stdlib.h>

static int current_side(const W2cTurn *turn)
{
    return turn->world->selection->movement->search->current_side;
}

int w2c_canRequestTempleQuest(const W2cTurn *turn)
{
    int side = current_side(turn);
    return turn->computer && turn->hide_sites && side >= 0 && side < 8 && !turn->computer->quest_active[side] &&
           turn->selected_hero && w2c_selectedTemple(turn) >= 0;
}

int w2c_hasActiveQuest(const W2cTurn *turn)
{
    int side = current_side(turn);
    if (!turn->computer || side < 0 || side >= 8 || !turn->computer->quest_active[side])
        return 0;
    int index = turn->computer->quest_hero[side];
    if (index < 0 || index >= turn->world->army_count)
        return 0;
    const W2cSelectedArmy *hero = &turn->world->armies[index];
    return hero->type == 28 && hero->position.x >= 0 && hero->position.y >= 0;
}

static int item_location(const W2cTurn *turn, const W2cItem *item, W2cPoint *p)
{
    const W2cArmyWorld *world = turn->world;
    if (item->location == 1) {
        p->x = item->x;
        p->y = item->y;
    } else if (item->location == 2 && item->carrier >= 0 && item->carrier < world->site_count) {
        *p = world->sites[item->carrier].position;
    } else if (item->location == 3 && item->carrier >= 0 && item->carrier < world->army_count) {
        *p = world->armies[item->carrier].position;
    } else {
        return 0;
    }
    return p->x >= 0 && p->x < W2C_MAP_WIDTH && p->y >= 0 && p->y < W2C_MAP_HEIGHT;
}

static void reveal_quest_point(W2cTurn *turn, W2cPoint p)
{
    const W2cSelection *selection = turn->world->selection;
    if (!selection->movement->search->hidden_map || !turn->world_map || !turn->world_map->overlay)
        return;
    unsigned tile = (unsigned)p.y * W2C_MAP_WIDTH + p.x;
    unsigned terrain = (uint8_t)turn->world->tiles[tile];
    int radius = selection->status == 2 || selection->movement->map.classes[terrain] == 10 ? 2 : 1;
    for (int y = p.y - radius; y <= p.y + radius; ++y)
        for (int x = p.x - radius; x <= p.x + radius; ++x)
            if (x >= 0 && x < W2C_MAP_WIDTH && y >= 0 && y < W2C_MAP_HEIGHT)
                turn->world_map->overlay[y * W2C_MAP_WIDTH + x] |= 0x20;
}

static int select_quest_item(W2cTurn *turn, W2cPoint hero, int distance, int side)
{
    if (!turn->economy.items)
        return -1;
    const W2cItem *items = turn->economy.items;
    W2cPoint p;
    int count = 0;
    for (int i = 0; i < 22; ++i)
        if (items[i].location == 2 && !w2c_itemReserved(&items[i]) && item_location(turn, &items[i], &p) &&
            abs(hero.x - p.x) < distance && abs(hero.y - p.y) < distance)
            ++count;
    if (!count)
        return -1;
    int selected = w2c_dice(turn->computer->random, 1, (int16_t)count, 0);
    for (int i = 0; i < 22; ++i) {
        if (w2c_itemReserved(&items[i]) || !item_location(turn, &items[i], &p) ||
            abs(hero.x - p.x) >= distance || abs(hero.y - p.y) >= distance || --selected)
            continue;
        int site = w2c_siteAt(turn->world, p);
        if (site >= 0)
            turn->world->sites[site].revealed_to |= (uint16_t)(1U << side);
        reveal_quest_point(turn, p);
        return i;
    }
    return -1;
}

static int select_quest_unit(const W2cTurn *turn, int side)
{
    const W2cArmyWorld *world = turn->world;
    int count = 0;
    for (int i = 0; i < 28; ++i)
        count += turn->unit_traits[i * 6] != 0;
    int selected = w2c_dice(turn->computer->random, 1, (int16_t)count, -1);
    int type = 25;
    for (int i = 0; i < 28; ++i)
        if (turn->unit_traits[i * 6] && selected-- == 0) {
            type = i;
            break;
        }
    for (int i = 0; i < world->army_count; ++i) {
        const W2cSelectedArmy *army = &world->armies[i];
        if (army->type == type && army->owner != side && army->position.x >= 0 && army->position.y >= 0)
            return type;
    }
    return -1;
}

static int select_quest_city(const W2cTurn *turn, int side, W2cPoint hero, int16_t urgent, W2cQuestType type)
{
    const W2cArmyWorld *world = turn->world;
    const W2cMovement *movement = world->selection->movement;
    const W2cSearch *map = movement->search;
    int later = map->edition == W2C_CLASSIC_111;
    int scored = later && type == W2C_QUEST_OCCUPY;
    int distance = type == W2C_QUEST_RAZE ? 60 : urgent ? 40 : 60;
    int chosen = -1, best = 0;
    for (int n = 0; n < (scored ? map->city_count : 200); ++n) {
        int i = scored ? map->city_count - 1 - n : w2c_dice(turn->computer->random, 1, map->city_count, -1);
        const W2cCity *city = &map->cities[i];
        unsigned tile = (unsigned)city->position.y * W2C_MAP_WIDTH + city->position.x;
        if (city->owner == side || movement->map.classes[(uint8_t)world->tiles[tile]] != 10)
            continue;
        if (scored) {
            int score = w2c_dice(turn->computer->random, 1, 50, 0);
            if (w2c_lordsDistance(hero.x, hero.y, city->position.x, city->position.y) < distance)
                score += 50;
            if (turn->world_map && turn->world_map->diplomacy_enabled && city->owner < 8 &&
                (turn->diplomacy[8 * side + city->owner] & 3) == 2)
                score += w2c_dice(turn->computer->random, 1, 50, 0);
            if (score > best) {
                best = score;
                chosen = i;
            }
        } else if (w2c_lordsDistance(hero.x, hero.y, city->position.x, city->position.y) <= distance || n > 99) {
            return n == 199 ? -1 : i;
        }
    }
    return chosen;
}

int w2c_assignTempleQuest(W2cTurn *turn, int16_t urgent)
{
    static const W2cQuestType normal[] = {W2C_QUEST_HERO, W2C_QUEST_ITEM, W2C_QUEST_UNIT, W2C_QUEST_ARMIES,
                                         W2C_QUEST_OCCUPY, W2C_QUEST_RAZE, W2C_QUEST_GOLD, W2C_QUEST_OCCUPY,
                                         W2C_QUEST_RAZE, W2C_QUEST_GOLD};
    static const W2cQuestType revised[] = {W2C_QUEST_HERO, W2C_QUEST_ITEM, W2C_QUEST_UNIT, W2C_QUEST_ARMIES,
                                          W2C_QUEST_OCCUPY, W2C_QUEST_RAZE, W2C_QUEST_GOLD, W2C_QUEST_OCCUPY,
                                          W2C_QUEST_OCCUPY, W2C_QUEST_RAZE, W2C_QUEST_GOLD};
    W2cArmyWorld *world = turn->world;
    W2cComputer *ai = turn->computer;
    const W2cSelectedArmy *hero = turn->selected_hero;
    int side = current_side(turn);
    if (!ai || !ai->random || !hero || side < 0 || side >= 8)
        return 0;
    int later = world->selection->movement->search->edition == W2C_CLASSIC_111;
    int can_raze = !later || (ai->combat && ai->combat->allow_raze);
    if (ai->combat && ai->combat->heroes && hero->experience >= 0 && hero->experience < 40)
        w2c_recordBattleHistory(turn, side, 3, 0, 0, ai->combat->heroes->name[hero->experience]);
    for (int attempt = 0; attempt < (urgent ? 3 : 256); ++attempt) {
        W2cQuestType type;
        if (!urgent)
            type = later ? revised[w2c_dice(ai->random, 1, 11, -1)] : normal[w2c_dice(ai->random, 1, 10, -1)];
        else if (attempt == 0)
            type = w2c_dice(ai->random, 1, 5, -1) == 0 && can_raze ? W2C_QUEST_RAZE : W2C_QUEST_OCCUPY;
        else
            type = attempt == 1 ? W2C_QUEST_ARMIES : W2C_QUEST_GOLD;
        int target = -1, goal = ai->quest_goal[side], progress = ai->quest_progress[side];
        switch (type) {
        case W2C_QUEST_HERO: {
            int count = 0;
            for (int i = 0; i < world->army_count; ++i)
                count += world->armies[i].type == 28 && world->armies[i].owner != side;
            if (count) {
                int choice = w2c_dice(ai->random, 1, (int16_t)count, 0);
                for (int i = world->army_count; i-- > 0;)
                    if (world->armies[i].type == 28 && world->armies[i].owner != side && --choice == 0) {
                        target = i;
                        break;
                    }
            }
            break;
        }
        case W2C_QUEST_ITEM:
            target = select_quest_item(turn, hero->position, urgent ? 30 : 50, side);
            break;
        case W2C_QUEST_UNIT:
            for (int roll = 0; roll < 5 && target < 0; ++roll)
                target = select_quest_unit(turn, side);
            break;
        case W2C_QUEST_ARMIES:
            if (!ai->quest_game_ended) {
                for (int n = 0; n < 200; ++n) {
                    int enemy = w2c_dice(ai->random, 1, 8, -1);
                    if (enemy == side || !turn->active[enemy] || n == 199)
                        continue;
                    goal = w2c_dice(ai->random, 1, 12, 10);
                    int count = 0;
                    for (int i = 0; later && i < world->army_count; ++i) {
                        const W2cSelectedArmy *army = &world->armies[i];
                        count += army->owner == enemy && army->position.x >= 0 && army->position.y >= 0;
                    }
                    if (!later || count >= goal) {
                        target = enemy;
                        progress = 0;
                    }
                    break;
                }
            }
            break;
        case W2C_QUEST_OCCUPY:
        case W2C_QUEST_RAZE:
            if (!ai->quest_game_ended && (type != W2C_QUEST_RAZE || can_raze))
                target = select_quest_city(turn, side, hero->position, urgent, type);
            break;
        case W2C_QUEST_GOLD:
            target = progress = 0;
            goal = w2c_dice(ai->random, 3, 300, 500);
            break;
        }
        if (target >= 0) {
            ai->quest_active[side] = 1;
            ai->quest_type[side] = type;
            ai->quest_hero[side] = (int16_t)(hero - world->armies);
            ai->quest_target[side] = (int16_t)target;
            ai->quest_goal[side] = (int16_t)goal;
            ai->quest_progress[side] = (int16_t)progress;
            ai->quest_notice[side] = 0;
            return 1;
        }
    }
    return 0;
}

W2cQuestReward w2c_chooseQuestReward(W2cTurn *turn, int16_t *amount)
{
    W2cArmyWorld *world = turn->world;
    W2cComputer *ai = turn->computer;
    W2cRandom *random = ai->random;
    int side = current_side(turn);
    int later = world->selection->movement->search->edition == W2C_CLASSIC_111;
    W2cPoint p = world->armies[ai->quest_hero[side]].position;
    if (!later && turn->cities_owned[side] < 10 && w2c_gameTurn(turn) > 15) {
        *amount = w2c_dice(random, 1, 3, 5);
        return W2C_QUEST_REWARD_ARMIES;
    }
    if (later || turn->gold[side] > 99) {
        int16_t choices[22], count = 0;
        if (turn->economy.items)
            for (int i = 0; i < 22; ++i) {
                const W2cItem *item = &turn->economy.items[i];
                if (item->location == 0 && (i >= 8 || i == side) && w2c_itemReserved(item))
                    choices[count++] = (int16_t)i;
            }
        if (count && w2c_dice(random, 1, 3, 0) == 1) {
            *amount = choices[w2c_dice(random, 1, count, -1)];
            return W2C_QUEST_REWARD_ITEM;
        }
        if (!count) {
            int nearest = -1, distance = later ? 10000 : 13;
            int eligible = 0;
            for (int i = 0; i < world->site_count; ++i) {
                const W2cSite *site = &world->sites[i];
                unsigned tile = (unsigned)site->position.y * W2C_MAP_WIDTH + site->position.x;
                if (!site->type || !site->rich || (site->revealed_to & (1U << side)) ||
                    (later && (site->type == 1 || (world->tiles[tile] & 0x4000))))
                    continue;
                eligible = 1;
                int x = abs(site->position.x - p.x), y = abs(site->position.y - p.y);
                int d = x > y ? x : y;
                if (d < distance) {
                    distance = d;
                    nearest = i;
                }
            }
            if (eligible && w2c_dice(random, 1, 3, 0) < (later ? 2 : 3)) {
                *amount = nearest >= 0 ? (int16_t)nearest : 0;
                return W2C_QUEST_REWARD_SITE;
            }
        }
        int ally = 1;
        if (later) {
            unsigned tile = (unsigned)p.y * W2C_MAP_WIDTH + p.x;
            if (world->selection->movement->map.classes[(uint8_t)world->tiles[tile]] != 10)
                for (int i = 0; i < 28; ++i)
                    if (turn->unit_traits[6 * i] == 2 && (i == 0 || !turn->unit_traits[6 * i - 4])) {
                        ally = 0;
                        break;
                    }
            ally = ally && (turn->gold[side] > 599 || w2c_dice(random, 1, 2, -1) != 0);
        } else {
            ally = w2c_dice(random, 1, 2, 0) == 1;
        }
        if (ally) {
            *amount = w2c_dice(random, 1, 3, 2);
            return W2C_QUEST_REWARD_ARMIES;
        }
    }
    *amount = w2c_dice(random, 2, 1000, 1000);
    return W2C_QUEST_REWARD_GOLD;
}

static void create_reward_army(W2cTurn *turn, int side, int type, W2cPoint p)
{
    W2cArmyWorld *world = turn->world;
    if (!turn->computer->unit_records)
        return;
    uint8_t record[W2C_TYPE_BYTES] = {0};
    w2c_armytypeLookup(turn->computer->unit_records, type, record);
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

void w2c_giveQuestReward(W2cTurn *turn, W2cQuestReward reward, int16_t amount)
{
    W2cComputer *ai = turn->computer;
    W2cArmyWorld *world = turn->world;
    int side = current_side(turn);
    W2cSearchEdition edition = world->selection->movement->search->edition;
    W2cSelectedArmy *hero = &world->armies[ai->quest_hero[side]];
    switch (reward) {
    case W2C_QUEST_REWARD_ITEM:
        if (turn->economy.items && amount >= 0 && amount < 22) {
            turn->economy.items[amount].location = 3;
            turn->economy.items[amount].carrier = ai->quest_hero[side];
        }
        break;
    case W2C_QUEST_REWARD_SITE:
        if (amount >= 0 && amount < world->site_count) {
            W2cSite *site = &world->sites[amount];
            site->revealed_to |= (uint16_t)(1U << side);
            if (!turn->levels[side]) {
                reveal_quest_point(turn, site->position);
                w2c_updateSiteTiles(turn, (int16_t)side);
            }
        }
        break;
    case W2C_QUEST_REWARD_GOLD: {
        int32_t sum = (int32_t)turn->gold[side] + amount;
        if (edition == W2C_CLASSIC_111 && sum > 30000)
            sum = 30000;
        turn->gold[side] = (int16_t)(uint16_t)sum;
        break;
    }
    case W2C_QUEST_REWARD_ARMIES: {
        int type = 19;
        if (edition != W2C_CLASSIC_102) {
            int16_t candidates[28], count = 0;
            for (int i = 0; i < 28; ++i)
                if (turn->unit_traits[6 * i] == 2)
                    candidates[count++] = (int16_t)i;
            int roll = w2c_dice(ai->random, 1, count, -1);
            type = roll >= 0 ? candidates[roll] : 25;
        }
        for (int i = 0; i < amount; ++i)
            create_reward_army(turn, side, type, hero->position);
        break;
    }
    }
    if (ai->combat && ai->combat->heroes && hero->experience >= 0 && hero->experience < 40) {
        w2c_recordBattleHistory(turn, side, 2, 0, 0, ai->combat->heroes->name[hero->experience]);
        w2c_addHeroExperience(ai->combat->heroes, hero, 10);
    }
    ai->quest_notice[side] = 1;
    ai->quest_reward_type[side] = reward;
    ai->quest_reward_value[side] = amount;
}

static void finish_quest(W2cTurn *turn, int side, int success)
{
    W2cComputer *ai = turn->computer;
    ai->quest_active[side] = 0;
    if (success) {
        int16_t amount;
        W2cQuestReward reward = w2c_chooseQuestReward(turn, &amount);
        w2c_giveQuestReward(turn, reward, amount);
    } else {
        ai->quest_notice[side] = -1;
    }
}

static int quest_hero_alive(W2cTurn *turn, int side)
{
    W2cComputer *ai = turn->computer;
    if (!ai || side < 0 || side >= 8 || !ai->quest_active[side])
        return 0;
    int index = ai->quest_hero[side];
    if (index < 0 || index >= turn->world->army_count || turn->world->armies[index].owner != side) {
        finish_quest(turn, side, 0);
        return 0;
    }
    return 1;
}

void w2c_checkBattleQuest(W2cTurn *turn, const W2cBattle *battle, int defender)
{
    int side = current_side(turn);
    W2cComputer *ai = turn->computer;
    if (!quest_hero_alive(turn, side)) {
        if (ai)
            ai->quest_battle_hero = 0;
        return;
    }
    int hero = ai->quest_hero[side], target = ai->quest_target[side];
    ai->quest_battle_hero = 0;
    for (int i = 0; i < battle->attacker_count; ++i)
        if (battle->attackers[i].index == hero)
            ai->quest_battle_hero = 1;
    if (!ai->quest_battle_hero)
        return;
    int type = ai->quest_type[side];
    for (int i = 0; i < battle->defender_count; ++i) {
        const W2cFighter *fighter = &battle->defenders[i];
        if (fighter->alive)
            continue;
        if ((type == W2C_QUEST_HERO && fighter->index == target) || (type == W2C_QUEST_UNIT && fighter->type == target)) {
            finish_quest(turn, side, 1);
            return;
        }
        if (type == W2C_QUEST_ARMIES && defender == target)
            ++ai->quest_progress[side];
    }
    if (type == W2C_QUEST_ARMIES && defender == target && ai->quest_progress[side] >= ai->quest_goal[side])
        finish_quest(turn, side, 1);
}

void w2c_checkQuest(W2cTurn *turn, W2cQuestEvent event, int actor, int value)
{
    int side = current_side(turn);
    if (!quest_hero_alive(turn, side))
        return;
    W2cComputer *ai = turn->computer;
    W2cArmyWorld *world = turn->world;
    const W2cMovement *movement = world->selection->movement;
    int hero = ai->quest_hero[side], type = ai->quest_type[side], target = ai->quest_target[side];
    if (event == W2C_QUEST_TAKE_ITEM) {
        if (type == W2C_QUEST_ITEM && actor == hero && value == target && target >= 0 && target < 22 &&
            turn->economy.items && turn->economy.items[target].location == 3 && turn->economy.items[target].carrier == hero) {
            turn->economy.items[target].location = 0;
            finish_quest(turn, side, 1);
        }
        return;
    }
    if (event == W2C_QUEST_VALIDATE) {
        if ((type == W2C_QUEST_HERO && (target < 0 || target >= world->army_count || world->armies[target].type != 28)) ||
            (type == W2C_QUEST_ARMIES && (target < 0 || target >= 8 || !turn->active[target])) ||
            (type == W2C_QUEST_ITEM && (target < 0 || target >= 22 || !turn->economy.items ||
                                       turn->economy.items[target].location == 0))) {
            finish_quest(turn, side, 0);
            return;
        }
    }
    if (event == W2C_QUEST_PILLAGE && type == W2C_QUEST_GOLD && ai->quest_battle_hero) {
        ai->quest_progress[side] = (int16_t)((uint16_t)ai->quest_progress[side] + (uint16_t)value);
        if (ai->quest_progress[side] >= ai->quest_goal[side])
            finish_quest(turn, side, 1);
        return;
    }
    if (type != W2C_QUEST_OCCUPY && type != W2C_QUEST_RAZE)
        return;
    if (target < 0 || target >= movement->search->city_count) {
        finish_quest(turn, side, 0);
        return;
    }
    const W2cCity *city = &movement->search->cities[target];
    unsigned tile = (unsigned)city->position.y * W2C_MAP_WIDTH + city->position.x;
    int intact = movement->map.classes[(uint8_t)world->tiles[tile]] == 10;
    if (event == W2C_QUEST_VALIDATE && (!intact || city->owner == side))
        finish_quest(turn, side, 0);
    if (event == W2C_QUEST_PILLAGE && intact && city->owner == side)
        finish_quest(turn, side, 0);
    if (event == W2C_QUEST_OCCUPIED && intact && city->owner == side)
        finish_quest(turn, side, type == W2C_QUEST_OCCUPY && ai->quest_battle_hero);
    if (event == W2C_QUEST_RAZED && !intact) {
        if (type == W2C_QUEST_OCCUPY)
            finish_quest(turn, side, 0);
        else if (city->owner == 15 && w2c_getCityAt(turn, world->armies[hero].position) == target)
            finish_quest(turn, side, ai->quest_battle_hero);
    }
}
