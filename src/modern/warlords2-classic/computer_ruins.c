#include "sites.h"
#include "combat.h"
#include "computer.h"
#include "groups.h"
#include "production.h"
#include "quests.h"
#include "search.h"
#include <stdio.h>
#include <string.h>
#include "computer_ruins_local.h"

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

/* The original's debug line (ds:0x5c88): the hero routines write it and show it only to a side of type 0, never
   the computer, so it has no effect on play. */
char w2c_computerDebugText[0x40];

/* The blessing flag of a temple by its rank among the sites: the word table at ds:0x958 holds 2, 4, 8 and 16. The
   1.02 and 1.02a originals cap the rank at 4 and read the word after the table (0x6353, the first bytes of a
   string) for every later temple; 1.11 callers test the rank themselves. */
uint16_t w2c_templeFlag(const W2cTurn *turn, int temple)
{
    if (temple < 4)
        return (uint16_t)(2U << temple);
    return turn->world->selection->movement->search->edition == W2C_CLASSIC_111 ? 0 : 0x6353;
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
            } else if ((later && temple >= 4) || (hero->flags & w2c_templeFlag(turn, temple)))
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
        if (range > limit)
            continue;
        if (range < targets->site_distance) {
            targets->site = (int16_t)i;
            targets->site_distance = (int16_t)range;
        }
        snprintf(w2c_computerDebugText, sizeof(w2c_computerDebugText), "Legal site %d, dist %d [%d] {current %d}", i,
                 range, limit, targets->site);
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
        army->flags = (uint16_t)(army->flags & ~0xa0u);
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

#ifdef W2C_COMPARE
/* The dos_check build (research/check-specs-lane9c.tsv) runs the original's march (1a8b:0001) as a logging stub,
   so the live call below goes through its hook there. Game builds call w2c_marchComputerStack itself. */
#include "pilot_r.h"
static int hero_assault_march(W2cTurn *turn, W2cPoint to, int silent)
{
    (void)turn;
    return W2C_CALL(w2c_marchComputerStackBlocks)(to.x, to.y, (int16_t)silent);
}
#define w2c_marchComputerStack hero_assault_march
#endif

/* 1.02 6087:0b75 (auto_str_hero_assault; 1.02a 604a:0b75, 1.11 628c:0bdd): sends the hero's stack to attack city
   `target` (order 1) and marches it. A stack of none returns at once. DOS trap (DECOMPILE_RULES 3.3, the DOS
   binary wins): at 6087:0c52 the original calls ai_collect_stack without keeping its result in `count`, so the
   test at 6087:0c75 (mov al, es:[bx+0x182]; mov ah, 0; cmp ax, [bp-2]) compares the city's garrison byte with an
   uninitialised stack word. The test below (garrison == party size, enemy within 10 or 15) is what the original
   intends; the original takes it only when that stale word happens to equal the garrison byte, never under the
   checker's non-zero stack fill. So 6087:0c7a..0cc1 are waived in research/check-specs-lane9c.tsv and the
   checker's inputs keep the garrison byte away from the party size. */
void w2c_sendComputerHeroAssault(W2cTurn *turn, int hero_index, int current_city, int target)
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
#ifdef W2C_COMPARE
#undef w2c_marchComputerStack
#endif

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
                w2c_sendComputerHeroAssault(turn, index, city, targets.city);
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
