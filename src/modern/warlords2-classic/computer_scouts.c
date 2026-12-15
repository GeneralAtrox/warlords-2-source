#include "sites.h"
#include "combat.h"
#include "computer.h"
#include "groups.h"
#include "production.h"
#include "quests.h"
#include "search.h"
#include <string.h>
#include "computer_ruins_local.h"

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
    if (city < 0 || !w2c_issueSoloScoutOrder(turn, index))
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

int w2c_scoutVisitSite(W2cTurn *turn, W2cSelectedArmy *army, W2cPoint nearby)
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
    army->flags = (uint16_t)(army->flags & ~0xa0u);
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
                army->flags = (uint16_t)(army->flags & ~0x40u);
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

void w2c_sendRuinScout(W2cTurn *turn, int index, int city)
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
        int assault = w2c_findScoutAssault(turn, index, nearby);
        if (assault >= 0 && w2c_issueSoloExpeditionOrder(turn, index, assault)) {
            w2c_marchComputerStack(turn, selection->leader->destination, 0);
            return;
        }
    }
    if (priority == 2 && frontier && w2c_scoutVisitSite(turn, army, nearby))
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
        army->flags |= 0x40;
    }
    if (rejected) {
        army->orders &= 0xf0;
        army->vector &= 1;
        army->flags = (uint16_t)(army->flags & ~0x20u);
    }
finish_order:
    army->reserved = 0;
    if (!turn->computer->encounter_result)
        army->destination.x = army->destination.y = -1;
}

void w2c_scoutFromCity(W2cTurn *turn, int index, int city)
{
    W2cSelectedArmy *army = &turn->world->armies[index];
    if (!w2c_issueSoloScoutOrder(turn, index))
        return;
    int attempts = army->movement_points / 5 + 2;
    while (attempts-- > 0) {
        W2cPoint previous = army->position;
        w2c_sendRuinScout(turn, index, city);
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
                army->flags = (uint16_t)(army->flags & ~0x20u);
                continue;
            }
            w2c_scoutWithArmy(turn, i);
            if (army->owner == side)
                ++*(flies ? flying : ground);
            if (turn->computer->encounter_result)
                return;
        }
}
