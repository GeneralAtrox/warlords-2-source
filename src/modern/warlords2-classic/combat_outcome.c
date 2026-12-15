#include "combat.h"
#include "sites.h"
#include "hero_inventory.h"
#include "quests.h"
#include <string.h>
#include "combat_local.h"

static void capture_city(W2cTurn *t, int city, int side)
{
    W2cCombat *combat = t->computer->combat;
    W2cCity *c = &combat->cities[city];
    W2cCityProduction *q = &t->production[city];
    int previous = c->owner;
    if (previous < 8) {
        int owned = t->cities_owned[previous];
        int share = owned < 2 ? t->gold[previous] : t->gold[previous] / owned;
        int loot = share > 0 ? share / 2 : 0;
        int32_t balance = (int32_t)t->gold[side] + loot;
        int late = t->world->selection->movement->search->edition == W2C_CLASSIC_111;
        t->gold[side] = (int16_t)(uint16_t)(late && balance > 30000 ? 30000 : balance);
        t->gold[previous] = (int16_t)((uint16_t)t->gold[previous] - 2u * (uint16_t)loot);
        if (late && t->gold[previous] < 0)
            t->gold[previous] = 0;
        if (t->world_map)
            t->world_map->region[city] = t->world_map->region[city] == side ? 15 : (uint8_t)previous;
    }
    c->owner = (uint8_t)side;
    q->active = 0;
    q->remaining = 0;
    q->vectoring = 0;
    w2c_setCityTiles(t->world, c->position, side);
    for (int y = c->position.y; y <= c->position.y + 1; ++y)
        for (int x = c->position.x; x <= c->position.x + 1; ++x) {
            uint16_t *word = &t->world->tiles[(unsigned)y * W2C_MAP_WIDTH + x];
            *word = (*word & 0xe0ffu) | ((uint16_t)side << 8);
            W2cPoint tile;
            tile.x = (int16_t)x;
            tile.y = (int16_t)y;
            w2c_revealComputerSearchStep(t, tile);
        }
    w2c_setTerrain(t->world->selection->movement, (int16_t)side, 1);
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner == previous && a->position.x == -1 && (a->orders & 15) == 1 && a->vector >> 1 == city)
            w2c_releaseArmy(a);
    }
    for (int i = 0; i < t->world->selection->movement->search->city_count; ++i) {
        W2cCityProduction *donor = &t->production[i];
        if (donor->vectoring && donor->vector_target.x == c->position.x &&
            donor->vector_target.y == c->position.y) {
            donor->vectoring = 0;
            donor->vector_target.x = donor->vector_target.y = 0;
            donor->remaining = 0;
            donor->current = -1;
        }
    }
    w2c_countCitiesOwned(t);
    w2c_computeUpkeep(t);
    w2c_recalcIncome(t);
}

int w2c_enterLandBattle(W2cTurn *t, const W2cBattle *battle)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    W2cCombat *combat = t->computer->combat;
    uint16_t tile = w->tiles[(unsigned)combat->contact.y * W2C_MAP_WIDTH + combat->contact.x];
    int terrain = s->movement->map.classes[(uint8_t)tile];
    int embark = (terrain == 2 || terrain == 3) && !(s->leader->flags & 0x1000) && s->status != 2;
    if (embark)
        s->group_movement_points = 0;
    if (s->multiple)
        s->group_movement_points = s->group_movement_points < combat->entry_cost
                                       ? 0
                                       : (int16_t)(s->group_movement_points - combat->entry_cost);
    for (int i = 0; i < battle->attacker_count; ++i) {
        W2cSelectedArmy *a = &w->armies[battle->attackers[i].index];
        if (embark && !t->unit_traits[6 * a->type] &&
            (a->type != 28 || !w2c_heroFlightItems(t, battle->attackers[i].index))) {
            a->flags |= 0x1000;
            a->movement_points = 0;
        }
        a->position = combat->contact;
        a->destination.x = a->destination.y = -1;
        a->movement_points =
            a->movement_points < combat->entry_cost ? 0 : (int8_t)(a->movement_points - combat->entry_cost);
    }
    return embark;
}


/* Returns whether any unit of the roster survived: the original carries it in DX to the item tally. */
static int count_roster_losses(W2cTurn *t, const W2cFighter *roster, int n, int victim, int opponent)
{
    W2cCombat *combat = t->computer->combat;
    int survived = 0;
    for (int i = 0; i < n; ++i) {
        if (roster[i].alive) {
            survived = 1;
            continue;
        }
        if (victim == 15)
            continue;
        int type = roster[i].type == 28 ? 2 : t->unit_traits[roster[i].type * 6 + 4] ? 1 : 0;
        add_counter(&combat->losses[victim][victim][type], 1);
        if (opponent != 15)
            add_counter(&combat->losses[opponent][victim][type], 1);
        if (roster[i].ship) {
            add_counter(&combat->losses[victim][victim][3], 1);
            if (opponent != 15)
                add_counter(&combat->losses[opponent][victim][3], 1);
        }
    }
    return survived;
}

/* 67cc:1aff. The defenders' heroes lose their items when an attacker and no defender is left, else the
   attackers' heroes do; the heroes' carried lists are taken even for side 15, which counts nothing. */
void w2c_recordBattleLosses(W2cTurn *t, const W2cBattle *battle, int side, int defender)
{
    int attackers_left = count_roster_losses(t, battle->attackers, battle->attacker_count, side, defender);
    int defenders_left = count_roster_losses(t, battle->defenders, battle->defender_count, defender, side);
    int fell = attackers_left && !defenders_left;
    const W2cFighter *losers = fell ? battle->defenders : battle->attackers;
    int count = fell ? battle->defender_count : battle->attacker_count;
    int victim = fell ? defender : side;
    int opponent = fell ? side : defender;
    for (int i = 0; i < count; ++i) {
        if (losers[i].type != 28)
            continue;
        w2c_listHeroInventory(t, losers[i].index, 0);
        for (int j = 0; j < t->economy.carried_count; ++j) {
            if (t->economy.carried[j] >= 8 || victim == 15)
                continue;
            add_counter(&t->computer->combat->losses[victim][victim][4], 1);
            if (opponent != 15)
                add_counter(&t->computer->combat->losses[opponent][victim][4], 1);
        }
    }
}

void w2c_addArmyStrength(W2cSelectedArmy *army, int8_t amount)
{
    int8_t total = (int8_t)((uint8_t)army->strength + (uint8_t)amount);
    army->strength = total < 10 ? total : 9;
}

void w2c_addHeroExperience(W2cHeroBattleRecords *heroes, const W2cSelectedArmy *a, int16_t points)
{
    if (a->type != 28 || a->experience < 0 || a->experience >= 40)
        return;
    uint8_t *record = &heroes->advancement[a->experience];
    uint16_t amount = (uint16_t)((*record >> 2) + points);
    *record = (uint8_t)((*record & 3) | ((amount < 60 ? amount : 60) << 2));
}

void w2c_recordBattleHistory(W2cTurn *t, int side, uint8_t priority, int detail, int city, const char *name)
{
    W2cHeroBattleRecords *heroes = t->computer->combat->heroes;
    uint8_t *event = heroes->history[side];
    /* The original compares the count and the priorities as signed bytes. */
    int slot = (int8_t)event[0];
    if (slot < 2)
        ++event[0];
    else {
        slot = (int8_t)event[1] <= (int8_t)event[2];
        if ((int8_t)event[1 + slot] <= (int8_t)priority)
            return;
    }
    event[1 + slot] = priority;
    event[3 + 2 * slot] = (uint8_t)detail;
    event[4 + 2 * slot] = (uint8_t)((uint16_t)detail >> 8);
    event[7 + 2 * slot] = (uint8_t)city;
    event[8 + 2 * slot] = (uint8_t)((uint16_t)city >> 8);
    /* The two text slots are 16 bytes apart. DOS takes the terminating byte
     * from the hero name even when it falls into the following packed field. */
    size_t destination = side * sizeof(heroes->history[0]) + 11 + 16 * slot;
    uint8_t *history = (uint8_t *)heroes->history;
    for (size_t i = 0; i < sizeof(heroes->name[0]); ++i, ++destination) {
        if (destination < sizeof(heroes->history))
            history[destination] = (uint8_t)name[i];
        else
            t->diplomacy[destination - sizeof(heroes->history)] = (uint8_t)name[i];
        if (!name[i])
            break;
    }
}

void w2c_dropDeadHeroItems(W2cTurn *t, int army, W2cPoint contact)
{
    W2cArmyWorld *w = t->world;
    t->computer->combat->heroes->active[w->armies[army].experience] = 0;
    w2c_listHeroInventory(t, army, 0);
    int side = w->selection->movement->search->current_side;
    int id = (uint8_t)w->tiles[(unsigned)contact.y * W2C_MAP_WIDTH + contact.x];
    int location = w->selection->movement->map.classes[id] == 2 ? 0 : 1;
    for (int i = 0; i < t->economy.carried_count; ++i) {
        int slot = t->economy.carried[i];
        W2cItem *item = &t->economy.items[slot];
        item->location = (int8_t)location;
        item->carrier = 0;
        item->x = contact.x;
        item->y = contact.y;
        if (slot == side) {
            int16_t sources[100];
            int count = w2c_citiesVectoringTo(t, -2, sources);
            for (int j = 0; j < count; ++j) {
                W2cCityProduction *q = &t->production[sources[j]];
                q->vectoring = 0;
                q->vector_target.x = q->vector_target.y = -1;
            }
        }
    }
}

void w2c_recordDefenderBattle(W2cTurn *t, const W2cBattle *battle, int side, int defender, int city)
{
    if (defender == 15)
        return;
    W2cAIPlayer *player = &t->computer->player[defender];
    int lost = 0;
    for (int i = 0; i < battle->defender_count; ++i) {
        lost += !battle->defenders[i].alive;
        if (battle->defenders[i].type == 28 && !battle->defenders[i].alive)
            add_counter(&player->opponent[0][side], 1);
    }
    add_counter(&player->opponent[1][side], lost);
    add_counter(&player->opponent[2][side], 1);
    add_counter(&player->opponent[3][side], lost == battle->defender_count);
    if (city >= 0) {
        add_counter(&player->opponent[4][side], 1);
        add_counter(&player->opponent[5][side], lost == battle->defender_count);
    }
}

void w2c_applyBattleOutcome(W2cTurn *t, const W2cBattle *battle, int city, int defender, int fortified)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    W2cCombat *combat = t->computer->combat;
    int side = s->movement->search->current_side;
    w2c_recordBattleLosses(t, battle, side, defender);
    if (city >= 0 && combat->attacker_won && battle->defender_count > 3 &&
        battle->attacker_count + battle->defender_count > 7) {
        const W2cSelectedArmy *hero = t->selected_hero;
        w2c_recordBattleHistory(t, side, 5, hero ? -1 : side, city,
                                hero ? combat->heroes->name[hero->experience] : "");
    }
    combat->attacker_losses = combat->defender_losses = 0;
    memset(s->armies, 0, sizeof(s->armies));
    w->group_count = 0;
    for (int i = 0; i < battle->attacker_count; ++i) {
        W2cSelectedArmy *a = &w->armies[battle->attackers[i].index];
        if (battle->attackers[i].alive) {
            s->armies[w->group_count++] = a;
            if (a->type == 28)
                w2c_addHeroExperience(combat->heroes, a, city >= 0 ? 2 : 1);
        } else {
            if (a->type == 28) {
                w2c_recordBattleHistory(t, a->owner, 1, city, 0, combat->heroes->name[a->experience]);
                w2c_dropDeadHeroItems(t, battle->attackers[i].index, combat->contact);
            }
            w2c_releaseArmy(a);
            ++combat->attacker_losses;
        }
    }
    s->leader = s->armies[0];
    for (int i = 0; i < battle->defender_count; ++i) {
        const W2cFighter *fighter = &battle->defenders[i];
        W2cSelectedArmy *a = &w->armies[fighter->index];
        if (!battle->defenders[i].alive) {
            if (a->type == 28) {
                w2c_recordBattleHistory(t, a->owner, 1, city, 0, combat->heroes->name[a->experience]);
                w2c_dropDeadHeroItems(t, fighter->index, combat->contact);
            }
            w2c_releaseArmy(a);
            ++combat->defender_losses;
        } else if (a->type == 28 && combat->roster_types[i] == 28) {
            /* Each edition tests the attacker-type array at the same index
             * before passing the surviving defender to the experience routine. */
            w2c_addHeroExperience(combat->heroes, a, 1);
        }
    }
    w2c_countCitiesOwned(t);
    w2c_computeUpkeep(t);
    w2c_recalcIncome(t);
    unsigned index = (unsigned)combat->contact.y * W2C_MAP_WIDTH + combat->contact.x;
    w->tiles[index] = (uint16_t)((w->tiles[index] & 0xf0ffu) | ((combat->attacker_won ? side : defender) << 8));
    if (fortified && combat->attacker_won)
        w->tiles[index] = (uint16_t)(w->tiles[index] & ~0x2000u);
    if (city >= 0 && combat->attacker_won)
        capture_city(t, city, side);
    else if (combat->attacker_won)
        w2c_revealComputerSearchStep(t, combat->contact);
    else
        w2c_refreshMapOwners(w);
}

void w2c_checkRegularMedals(W2cTurn *t, const W2cBattle *battle)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    /* A regular stack with no hero can still consume the first medal roll. */
    int eligible = (battle->attacker_count >= 2 && battle->defender_count >= 2) ||
                   (w2c_gameTurn(t) < 20 && battle->defender_count && battle->defenders[0].strength > 3);
    int regular = 0, embarked = 0;
    for (int i = 0; i < w->group_count; ++i) {
        regular += s->armies[i]->type != 28 && !t->unit_traits[s->armies[i]->type * 6 + 4];
        embarked |= s->armies[i]->flags & 0x1000;
    }
    if (!eligible || !regular || embarked)
        return;
    int decorated = 0;
    for (int i = 0; i < w->army_count; ++i) {
        const W2cSelectedArmy *a = &w->armies[i];
        if (a->owner == s->movement->search->current_side && a->type != 28 &&
            !t->unit_traits[a->type * 6 + 4] && a->experience > 0)
            ++decorated;
    }
    int threshold = 40 - 5 * decorated;
    if (threshold < 12)
        threshold = 12;
    if (w2c_dice(t->computer->random, 1, 100, 0) >= threshold || !t->selected_hero)
        return;
    int chosen = w2c_dice(t->computer->random, 1, (int16_t)regular, -1);
    for (int i = 0; i < w->group_count; ++i) {
        W2cSelectedArmy *a = s->armies[i];
        if (a->type == 28 || t->unit_traits[a->type * 6 + 4] || chosen-- != 0)
            continue;
        if (a->experience < 4) {
            ++a->experience;
            if (a->strength > 14)
                ++a->base_movement;
            else
                w2c_addArmyStrength(a, 1);
        }
        break;
    }
}
