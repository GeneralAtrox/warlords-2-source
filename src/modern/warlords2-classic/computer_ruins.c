#include "sites.h"
#include "combat.h"
#include "computer.h"
#include "groups.h"
#include "production.h"
#include "quests.h"
#include "search.h"
#include <string.h>

static int in_map(W2cPoint p)
{
    return p.x >= 0 && p.x < W2C_MAP_WIDTH && p.y >= 0 && p.y < W2C_MAP_HEIGHT;
}

static unsigned square(W2cPoint p)
{
    return (unsigned)p.y * W2C_MAP_WIDTH + p.x;
}

static W2cPoint map_point(int x, int y)
{
    W2cPoint p;
    p.x = (int16_t)x;
    p.y = (int16_t)y;
    return p;
}

static int distance(W2cPoint a, W2cPoint b)
{
    return w2c_lordsDistance(a.x, a.y, b.x, b.y);
}

int w2c_computerCanSearchSite(const W2cTurn *turn, int site, int army)
{
    const W2cArmyWorld *world = turn->world;
    const W2cMovement *movement = world->selection->movement;
    const W2cSearch *search = movement->search;
    const W2cSite *s = &world->sites[site];
    int later = search->edition == W2C_CLASSIC_111;
    int limit = 2 * w2c_gameTurn(turn);
    if (!later || !turn->computer->player[search->current_side].settings[0x48 / 2])
        limit += (later ? 10 : 3) + (s->rich ? 12 : 0);
    uint16_t tile = world->tiles[square(s->position)];
    return distance(s->position, world->armies[army].position) < limit &&
           w2c_visibleNearArmy(turn, s->position) && movement->map.classes[(uint8_t)tile] == 11 &&
           (s->type == 1 || !(tile & 0x4000));
}

void w2c_findComputerRuin(W2cTurn *turn, int slot, const int16_t heroes[6], W2cHeroRuinTargets *targets)
{
    const W2cArmyWorld *world = turn->world;
    const W2cSearch *search = world->selection->movement->search;
    const W2cSelectedArmy *hero = &world->armies[heroes[slot]];
    int later = search->edition == W2C_CLASSIC_111;
    int order = hero->orders & 15;
    int limit = (later ? order != 0 : order == 1) ? 5 : 25;
    int side = search->current_side;
    int twice_round = 2 * w2c_gameTurn(turn);
    if (later && turn->computer->player[side].settings[0x48 / 2] && twice_round < limit)
        limit = twice_round;
    targets->temple = targets->site = -1;
    targets->temple_distance = targets->site_distance = 100;
    int temple_count = 0;
    for (int i = 0; i < world->site_count; ++i) {
        const W2cSite *site = &world->sites[i];
        int temple = site->type == 1 ? temple_count++ : -1;
        if (!w2c_computerCanSearchSite(turn, i, heroes[slot]))
            continue;
        int range = distance(site->position, hero->position);
        if (temple >= 0) {
            int temple_limit = later && limit > 11 ? 11 : limit;
            if (turn->hide_sites && !turn->computer->quest_active[side] && range < temple_limit &&
                range < targets->temple_distance) {
                targets->temple = (int16_t)i;
                targets->temple_distance = (int16_t)range;
            } else if (temple >= 4 || (hero->flags & (2U << temple)))
                continue;
        } else {
            int taken = 0;
            for (int j = 0; j < 6; ++j) {
                if (j == slot || heroes[j] < 0)
                    continue;
                const W2cSelectedArmy *other = &world->armies[heroes[j]];
                taken |= (other->orders & 15) == 3 && (other->vector >> 1) == i;
            }
            if (taken)
                continue;
        }
        if (range <= limit && range < targets->site_distance) {
            targets->site = (int16_t)i;
            targets->site_distance = (int16_t)range;
        }
    }
}

int w2c_chooseComputerHeroGoal(W2cTurn *turn, const W2cHeroTargets *targets, int current_city)
{
    W2cRandom *random = turn->computer->random;
    const W2cSearch *search = turn->world->selection->movement->search;
    const W2cAIPlayer *player = &turn->computer->player[search->current_side];
    int order = targets->ruins.temple >= 0;
    int site_bias = search->edition == W2C_CLASSIC_111 ? 20 : 0;
    int temple_roll = w2c_dice(random, 1, 20, (int16_t)site_bias);
    int best = order ? 100 - targets->ruins.temple_distance + temple_roll : 0;
    int score = 100 - targets->ruins.site_distance + w2c_dice(random, 1, 20, (int16_t)site_bias);
    if (targets->ruins.site >= 0 && score > best) {
        order = 3;
        best = score;
    }
    if (current_city < 0 || player->garrison[current_city] > 4) {
        score = 100 - targets->city_distance + w2c_dice(random, 1, 20, 0);
        if (targets->city >= 0 && score > best) {
            order = 4;
            best = score;
        }
        score = 100 - targets->item_distance + w2c_dice(random, 1, 20, 0);
        if (targets->item >= 0 && score > best)
            order = 2;
    }
    return order;
}

static void find_ground_item(W2cTurn *turn, int slot, const int16_t heroes[6], W2cHeroTargets *targets)
{
    if (!turn->economy.items)
        return;
    W2cArmyWorld *world = turn->world;
    const W2cSelectedArmy *hero = &world->armies[heroes[slot]];
    const W2cSearch *search = world->selection->movement->search;
    int order = hero->orders & 15;
    int limit = order == 1 ? 5 : 15;
    if (search->edition == W2C_CLASSIC_111) {
        int carried = 0;
        for (int i = 0; i < 22; ++i)
            carried += turn->economy.items[i].location == 3 && turn->economy.items[i].carrier == heroes[slot];
        if (carried >= 3)
            return;
        limit = order ? 5 : 25;
    }
    for (int i = 22; i-- > 0;) {
        const W2cItem *item = &turn->economy.items[i];
        W2cPoint p = map_point(item->x, item->y);
        if (item->location != 1 || !in_map(p) || !w2c_visibleNearArmy(turn, p))
            continue;
        int city = w2c_getCityAt(turn, p);
        if (city >= 0 && search->cities[city].owner != hero->owner)
            continue;
        int d = distance(p, hero->position), taken = 0;
        for (int j = 0; j < 6; ++j)
            if (j != slot && heroes[j] >= 0) {
                const W2cSelectedArmy *other = &world->armies[heroes[j]];
                taken |= (other->orders & 15) == 2 && (other->vector >> 1) == i;
            }
        if (!taken && d <= limit && d < targets->item_distance) {
            targets->item = (int16_t)i;
            targets->item_distance = (int16_t)d;
        }
    }
}

static void select_hero_party(W2cTurn *turn, W2cSelectedArmy *party[8], int count, int order, int target)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *selection = world->selection;
    int side = selection->movement->search->current_side;
    int group = count > 1 ? w2c_freeArmyGroupId(turn, 0) : 0;
    int grade = -1;
    selection->leader = 0;
    memcpy(selection->armies, party, sizeof(selection->armies));
    for (int i = 0; i < count; ++i) {
        W2cSelectedArmy *army = party[i];
        int strength = world->strength[29 * side + army->type];
        if (strength > grade) {
            grade = strength;
            selection->leader = army;
        }
        army->orders = (army->orders & 0xf0) | (uint8_t)order;
        army->vector = (uint8_t)((army->vector & 1) | (target << 1));
        army->reserved = (uint8_t)group;
        army->flags &= (uint16_t)~0xa0U;
        w2c_setArmyOrderTarget(turn, army, order, target);
    }
    if (selection->leader)
        w2c_stackMovementMode(turn);
}

static int collect_hero_party(W2cTurn *turn, int hero_index, W2cSelectedArmy *party[8])
{
    W2cArmyWorld *world = turn->world;
    const W2cSelectedArmy *hero = &world->armies[hero_index];
    int count = 0;
    for (int i = world->army_count; i-- > 0 && count < 8;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->owner == hero->owner && army->base_movement >= 12 &&
            (army->orders & 0x7f) == (hero->orders & 0x7f) &&
            army->position.x == hero->position.x && army->position.y == hero->position.y)
            party[count++] = army;
    }
    return count;
}

int w2c_issueComputerRuinOrder(W2cTurn *turn, int hero_index, int site, int current_city)
{
    W2cSelectedArmy *hero = &turn->world->armies[hero_index], *party[8] = {0};
    int count = collect_hero_party(turn, hero_index, party);
    if (!count)
        return 0;
    if (current_city >= 0) {
        int enemy = w2c_nearestArmyDistance(turn, hero->position, -1);
        W2cSelectedArmy *escort = NULL;
        for (int i = 0; i < count; ++i) {
            W2cSelectedArmy *army = party[i];
            if (turn->unit_traits[6 * army->type])
                escort = army;
        }
        if (escort || enemy >= 15) {
            memset(party, 0, sizeof(party));
            party[0] = hero;
            party[1] = escort;
            count = escort ? 2 : 1;
        }
        int garrison = turn->computer->player[hero->owner].garrison[current_city];
        if (garrison == count && count <= 2 && enemy < 15)
            return 0;
        if (count == 3) {
            memset(party, 0, sizeof(party));
            party[0] = hero;
            count = 1;
        }
    }
    select_hero_party(turn, party, count, 3, site);
    return turn->world->selection->leader != NULL;
}

static void send_hero_assault(W2cTurn *turn, int hero_index, int current_city, int target)
{
    W2cSelectedArmy *hero = &turn->world->armies[hero_index], *party[8] = {0};
    int count = collect_hero_party(turn, hero_index, party);
    if (!count)
        return;
    if (current_city >= 0 && turn->computer->player[hero->owner].garrison[current_city] == count &&
        w2c_nearestArmyDistance(turn, hero->position, -1) < (w2c_gameTurn(turn) < 6 ? 10 : 15))
        return;
    select_hero_party(turn, party, count, 1, target);
    W2cSelectedArmy *leader = turn->world->selection->leader;
    if (leader)
        w2c_marchComputerStack(turn, leader->destination, 0);
}

void w2c_findHeroEnemyCity(W2cTurn *turn, int hero_index, int16_t *city, int16_t *range)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *selection = world->selection;
    const W2cSearch *search = selection->movement->search;
    const W2cAIPlayer *player = &turn->computer->player[search->current_side];
    const W2cSelectedArmy *hero = &world->armies[hero_index];
    W2cSelectedArmy *party[8] = {0}, *old_party[8], *leader = selection->leader;
    int16_t multiple = selection->multiple;
    int count = collect_hero_party(turn, hero_index, party);
    *city = *range = -1;
    if (!count)
        return;
    *range = 20;
    if (!turn->diplomacy)
        return;
    int committed = (hero->orders & 15) == 1 ? hero->vector >> 1 : -1;
    int threshold = count < 3 ? 95 : 75;
    int highest = 0;
    memcpy(old_party, selection->armies, sizeof(old_party));
    memcpy(selection->armies, party, sizeof(selection->armies));
    selection->leader = party[0];
    selection->multiple = count > 1;
    for (int i = search->city_count; i-- > 0;) {
        const W2cCity *candidate = &search->cities[i];
        int owner = candidate->owner;
        W2cPoint p = candidate->position;
        if (owner >= 8 || (player->flags[i] & 1) ||
            selection->movement->map.classes[(uint8_t)world->tiles[square(p)]] != 10 ||
            (turn->diplomacy[8 * hero->owner + owner] & 3) != 2)
            continue;
        int distance_to_city = distance(p, hero->position);
        if (distance_to_city > *range && i != committed)
            continue;
        int score = w2c_estimateComputerCityAttack(turn, i);
        if (score < 0)
            continue;
        if (i == committed)
            score += 20;
        if (score >= threshold && (score > highest || (score == highest && distance_to_city < *range))) {
            *city = (int16_t)i;
            *range = (int16_t)distance_to_city;
            highest = score;
        }
    }
    selection->leader = leader;
    selection->multiple = multiple;
    memcpy(selection->armies, old_party, sizeof(old_party));
}

static int is_ruin(const W2cSite *site)
{
    return site->type != 1 && site->type != 3;
}

static void reconsider_ruin_order(W2cTurn *turn, int hero_index, int city)
{
    W2cArmyWorld *world = turn->world;
    W2cSelectedArmy *hero = &world->armies[hero_index];
    int site = hero->vector >> 1;
    if (site < world->site_count && w2c_computerCanSearchSite(turn, site, hero_index)) {
        if (is_ruin(&world->sites[site]) && w2c_issueComputerRuinOrder(turn, hero_index, site, city))
            w2c_marchComputerStack(turn, world->sites[site].position, 0);
        return;
    }
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->owner == hero->owner && (army->orders & 15) == 3 &&
            army->position.x == hero->position.x && army->position.y == hero->position.y) {
            army->orders &= 0xf0;
            army->vector &= 1;
            army->destination.x = army->destination.y = -1;
        }
    }
}

void w2c_runComputerRuinGoals(W2cTurn *turn, const W2cAIHeroes *heroes)
{
    W2cArmyWorld *world = turn->world;
    const W2cSearch *search = world->selection->movement->search;
    W2cComputer *computer = turn->computer;
    int side = search->current_side;
    for (int slot = 6; slot-- > 0;) {
        int index = heroes->index[slot];
        if (index < 0)
            continue;
        W2cSelectedArmy *hero = &world->armies[index];
        if (!in_map(hero->position) || hero->owner != side ||
            (computer->quest_active[side] && computer->quest_hero[side] == index))
            continue;
        int city = heroes->city[slot];
        if (search->edition == W2C_CLASSIC_111 && heroes->site[slot] >= 0 && hero->movement_points > 0) {
            int site = heroes->site[slot];
            if (is_ruin(&world->sites[site]) && w2c_computerCanSearchSite(turn, site, index)) {
                w2c_selectArmyGroup(turn, hero);
                int16_t reward;
                w2c_visitRuinAfterMarch(turn, &reward);
            }
        }
        if (!computer->encounter_result && hero->owner == side && (hero->orders & 15) == 3)
            reconsider_ruin_order(turn, index, city);
        for (int pass = 0; pass < 2 && !computer->encounter_result && hero->owner == side &&
             hero->movement_points > 3; ++pass) {
            W2cHeroTargets targets;
            targets.city = targets.item = -1;
            targets.city_distance = targets.item_distance = 100;
            w2c_findComputerRuin(turn, slot, heroes->index, &targets.ruins);
            find_ground_item(turn, slot, heroes->index, &targets);
            w2c_findHeroEnemyCity(turn, index, &targets.city, &targets.city_distance);
            int goal = w2c_chooseComputerHeroGoal(turn, &targets, city);
            if (goal == 4)
                send_hero_assault(turn, index, city, targets.city);
            if (goal != 3)
                break;
            int site = targets.ruins.site;
            if (!is_ruin(&world->sites[site]) ||
                !w2c_issueComputerRuinOrder(turn, index, site, city) ||
                w2c_marchComputerStack(turn, world->sites[site].position, 0) != 4)
                break;
        }
        if (computer->encounter_result)
            return;
    }
}

static int count_unseen(const W2cSearch *search, W2cPoint center)
{
    int unseen = 0;
    for (int x = center.x - 1; x <= center.x + 1; ++x)
        for (int y = center.y - 1; y <= center.y + 1; ++y) {
            W2cPoint p = map_point(x, y);
            unseen += in_map(p) && !(search->visibility[square(p)] & 32);
        }
    return unseen;
}

int16_t w2c_revealComputerSearchStep(W2cTurn *turn, W2cPoint position)
{
    const W2cSelection *selection = turn->world->selection;
    const W2cMovement *movement = selection->movement;
    if (!movement->search->hidden_map || !turn->world_map)
        return 0;
    int radius = selection->status == 2 ||
                 movement->map.classes[(uint8_t)turn->world->tiles[square(position)]] == 10 ? 2 : 1;
    int16_t revealed = 0;
    for (int x = position.x - radius; x <= position.x + radius; ++x)
        for (int y = position.y - radius; y <= position.y + radius; ++y) {
            W2cPoint p = map_point(x, y);
            if (in_map(p)) {
                uint8_t *tile = &turn->world_map->overlay[square(p)];
                revealed |= (*tile & 32) == 0;
                *tile |= 32;
            }
        }
    return revealed;
}

int w2c_findRuinAllySearch(W2cTurn *turn, int army, W2cPoint *frontier, int16_t *priority, W2cPoint *target)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *selection = world->selection;
    const W2cMovement *movement = selection->movement;
    const W2cSearch *search = movement->search;
    const W2cSelectedArmy *a = &world->armies[army];
    W2cPoint p = a->position, home = p;
    if (a->home_city >= 0 && a->home_city < search->city_count)
        home = search->cities[a->home_city].position;
    int embarked = (a->flags & 0x1000) != 0;
    int sea = embarked, best = 0;
    *priority = 0;
    if (w2c_dice(turn->computer->random, 1, 4, -1) == 0 && a->type != 28 &&
        movement->map.classes[(uint8_t)world->tiles[square(p)]] == 10 && w2c_inPortCity(&movement->map, p))
        sea = 1;
    for (int x = p.x - 5; x < p.x + 5; ++x)
        for (int y = p.y - 5; y < p.y + 5; ++y) {
            W2cPoint candidate = map_point(x, y);
            if (!in_map(candidate))
                continue;
            unsigned at = square(candidate);
            uint16_t tile = world->tiles[at];
            uint8_t visible = search->visibility[at];
            int terrain = movement->map.classes[(uint8_t)tile];
            if (terrain == 10) {
                if (((tile >> 8) & 15) != search->current_side &&
                    (selection->status == 2 || distance(candidate, p) < 4) &&
                    (!embarked || w2c_inPortCity(&movement->map, candidate)) &&
                    w2c_visibleNearArmy(turn, candidate)) {
                    *priority = 1;
                    *target = candidate;
                }
                continue;
            }
            if (terrain == 11 && !*priority && !embarked && w2c_visibleNearArmy(turn, candidate)) {
                *priority = 2;
                *target = candidate;
            }
            int road = (visible & 31) != 0;
            if ((visible & 32) || (selection->status != 2 &&
                ((!road && !(selection->bonus & 1) && terrain == 5) || !movement->map.move_cost[terrain])))
                continue;
            int unseen = count_unseen(search, candidate);
            if (unseen <= 1)
                continue;
            int water = terrain == 2 || terrain == 3;
            int bonus = sea ? (water ? 200 : 0) : (water ? 0 : (terrain != 5 ? 100 : 0) + (road ? 200 : 0));
            int from_home = distance(candidate, home);
            int score = w2c_dice(turn->computer->random, 1, 10, 0) + 2 * distance(candidate, p) +
                        from_home + unseen * 10 + bonus;
            if (sea && bonus)
                score += 10 * (from_home < 50 ? from_home : 50);
            if (score > best) {
                best = score;
                *frontier = candidate;
            }
        }
    return best != 0;
}

static int find_hidden_city(W2cTurn *turn, W2cPoint from, W2cPoint *destination)
{
    const W2cMovement *movement = turn->world->selection->movement;
    const W2cSearch *search = movement->search;
    const W2cAIPlayer *player = &turn->computer->player[search->current_side];
    int best = 10000, target = -1;
    for (int city = search->city_count; city-- > 0;) {
        W2cPoint p = search->cities[city].position;
        if (!(player->flags[city] & 1) || movement->map.classes[(uint8_t)turn->world->tiles[square(p)]] != 10)
            continue;
        int score = distance(p, from) + w2c_dice(turn->computer->random, 1, 10, 0);
        if (score < best) {
            best = score;
            target = city;
        }
    }
    if (target < 0)
        return 0;
    *destination = search->cities[target].position;
    --destination->x;
    --destination->y;
    return 1;
}

int w2c_findScoutAssault(W2cTurn *turn, int index, W2cPoint nearby)
{
    W2cArmyWorld *world = turn->world;
    const W2cSelection *selection = world->selection;
    const W2cSearch *search = selection->movement->search;
    const W2cSelectedArmy *army = &world->armies[index];
    W2cAIPlayer *player = &turn->computer->player[search->current_side];
    int city = -1;
    for (int i = search->city_count; i-- > 0;) {
        W2cPoint p = search->cities[i].position;
        if (search->cities[i].owner == search->current_side || i == player->settings[0x46 / 2] ||
            selection->movement->map.classes[(uint8_t)world->tiles[square(p)]] != 10 ||
            distance(p, nearby) > 2 || !w2c_mayAttackCity(turn, i))
            continue;
        if (player->flags[i] & 1)
            w2c_checkCitySeen(turn, i);
        if (!(player->flags[i] & 1)) {
            city = i;
            break;
        }
    }
    if (city < 0)
        return -1;
    int threshold = 75;
    if (army->type != 28 && army->strength < 4) {
        int half_round = w2c_gameTurn(turn) / 2;
        if (half_round > 10)
            half_round = 10;
        if (player->settings[3] < search->city_count / 10)
            threshold = 50;
        else if (player->settings[1] <= half_round)
            threshold = 40;
    }
    return w2c_estimateComputerCityAttack(turn, city) >= threshold ? city : -1;
}

static int visit_scout_temple(W2cTurn *turn, W2cSelectedArmy *army, W2cPoint nearby)
{
    W2cArmyWorld *world = turn->world;
    int site = w2c_siteAt(world, nearby);
    uint16_t tile = world->tiles[square(nearby)];
    int owner = (tile >> 8) & 15;
    if (site < 0 || world->sites[site].type != 1 || (owner != 15 && owner != army->owner))
        return 0;
    int temple = 0;
    for (int i = 0; i < site; ++i)
        temple += world->sites[i].type == 1;
    if (temple >= 4 || (army->flags & (2U << temple)))
        return 0;

    army->orders = (army->orders & 0xf0) | 4;
    army->vector &= 1;
    army->flags &= (uint16_t)~0xa0U;
    if (w2c_marchComputerStack(turn, nearby, 0) == 1)
        return 0;
    if (army->position.x == nearby.x && army->position.y == nearby.y) {
        if (army->movement_points > 0) {
            world->selection->leader = army;
            if (army->type != 28 || !(tile & 0x4000))
                w2c_blessArmiesAtTemple(turn, (int16_t)site);
            if (army->type == 28) {
                if (turn->hide_sites && !turn->computer->quest_active[army->owner])
                    w2c_assignTempleQuest(turn, 1);
                army->flags &= (uint16_t)~0x40U;
            }
        }
    } else if (army->flags & 0x1000) {
        army->flags |= (uint16_t)(2U << temple);
    }
    army->flags |= 0x20;
    army->orders &= 0xf0;
    army->vector &= 1;
    return 1;
}

static void send_ruin_scout(W2cTurn *turn, int index, int city)
{
    W2cArmyWorld *world = turn->world;
    W2cSelectedArmy *army = &world->armies[index];
    W2cSelection *selection = world->selection;
    W2cPoint destination = {-1, -1}, nearby = {-1, -1};
    int16_t priority;
    selection->leader = army;
    w2c_stackMovementMode(turn);
    if (army->movement_points < 2)
        return;
    int frontier = w2c_findRuinAllySearch(turn, index, &destination, &priority, &nearby);
    if (priority == 1 && frontier) {
        int city = w2c_findScoutAssault(turn, index, nearby);
        if (city >= 0 && w2c_issueSoloExpeditionOrder(turn, index, city)) {
            w2c_marchComputerStack(turn, selection->leader->destination, 0);
            return;
        }
    }
    if (priority == 2 && frontier && visit_scout_temple(turn, army, nearby))
        goto finish_order;
    selection->leader = army;
    int rejected = 1;
    int found = frontier || (turn->unit_traits[6 * army->type] && find_hidden_city(turn, army->position, &destination));
    if (!found && city >= 0) {
        int8_t reservations[100] = {0};
        int target = w2c_unreservedNeutral(turn, city, reservations);
        if (target != 255) {
            destination = selection->movement->search->cities[target].position;
            found = 1;
        }
    }
    if (found) {
        army->flags |= 0x200;
        rejected = w2c_marchComputerStack(turn, destination, 0) == 1;
    }
    if (rejected) {
        army->orders &= 0xf0;
        army->vector &= 1;
        army->flags &= (uint16_t)~0x20U;
    }
finish_order:
    army->reserved = 0;
    if (!turn->computer->encounter_result)
        army->destination.x = army->destination.y = -1;
}

void w2c_scoutFromCity(W2cTurn *turn, int index, int city)
{
    W2cSelectedArmy *army = &turn->world->armies[index];
    W2cSelection *selection = turn->world->selection;
    army->orders = (army->orders & 0xf0) | 4;
    army->flags = (army->flags & (uint16_t)~0xa0U) | 0x20;
    army->vector &= 1;
    army->reserved = 0;
    memset(selection->armies, 0, sizeof(selection->armies));
    selection->armies[0] = army;
    int attempts = army->movement_points / 5 + 2;
    while (attempts-- > 0) {
        W2cPoint previous = army->position;
        send_ruin_scout(turn, index, city);
        if (turn->computer->encounter_result || army->movement_points < 4 || !(army->flags & 0x20) ||
            (army->position.x == previous.x && army->position.y == previous.y))
            break;
    }
}

void w2c_scoutWithArmy(W2cTurn *turn, int index)
{
    w2c_scoutFromCity(turn, index, -1);
}

void w2c_followRuinAllies(W2cTurn *turn, W2cPoint position)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *selection = world->selection;
    W2cSelectedArmy *hero = turn->selected_hero, *leader = selection->leader, *party[8];
    int side = selection->movement->search->current_side;
    memcpy(party, selection->armies, sizeof(party));
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->owner != side || (army->orders & 15) || !turn->unit_traits[6 * army->type + 4] ||
            army->position.x != position.x || army->position.y != position.y)
            continue;
        w2c_scoutWithArmy(turn, i);
        if (turn->computer->encounter_result)
            break;
    }
    selection->leader = leader;
    memcpy(selection->armies, party, sizeof(party));
    if (leader)
        w2c_stackMovementMode(turn);
    turn->selected_hero = hero;
}

void w2c_resumeComputerScouts(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    const W2cSearch *search = world->selection->movement->search;
    if (!search->hidden_map || !search->visibility)
        return;
    int side = search->current_side;
    W2cAIPlayer *player = &turn->computer->player[side];
    int rally = 0;
    for (int city = search->city_count; city-- > 0;)
        rally |= search->cities[city].owner == side && player->role[city] == 7;
    int16_t *ground = &player->settings[0x22 / 2], *flying = &player->settings[0x24 / 2];
    *ground = *flying = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = world->army_count; i-- > 0;) {
            W2cSelectedArmy *army = &world->armies[i];
            if (army->owner != side || army->position.x < 0 || !(army->flags & 0x20) ||
                (army->type == 28) != (pass == 0))
                continue;
            int flies = turn->unit_traits[6 * army->type] != 0;
            if ((army->type == 28 && rally) || (flies && *flying > 7 && army->strength < 4)) {
                army->orders &= 0xf0;
                army->vector &= 1;
                army->flags &= (uint16_t)~0x20U;
                continue;
            }
            w2c_scoutWithArmy(turn, i);
            if (army->owner == side)
                ++*(flies ? flying : ground);
            if (turn->computer->encounter_result)
                return;
        }
}
