#include "combat.h"
#include "sites.h"
#include "hero_inventory.h"
#include "quests.h"
#include <string.h>

int w2c_combatTerrainClass(const W2cMovement *movement, W2cPoint p)
{
    uint16_t tile = movement->map.tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
    if (tile & 0x2000)
        return 0;
    switch (movement->map.classes[(uint8_t)tile]) {
    case 10:
    case 11:
        return 0;
    case 4:
        return 2;
    case 5:
    case 6:
        return 3;
    default:
        return 1;
    }
}

static int row_word(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | (uint16_t)p[1] << 8);
}

typedef struct {
    int terrain_bonus, enemy_penalty, ignore_fort, ignore_group, fort_bonus, ignore_hero, leadership;
} BattleBonuses;

void w2c_readHeroBattleRecords(W2cHeroBattleRecords *h, const uint8_t scenario[12001])
{
    memcpy(h->name, scenario + 0x223, sizeof(h->name));
    for (int i = 0; i < 40; ++i)
        h->active[i] = (int16_t)row_word(scenario + 0x543 + 2 * i);
    memcpy(h->advancement, scenario + 0x5e3, sizeof(h->advancement));
    memcpy(h->history, scenario + 0x13e3, sizeof(h->history));
}

static void add_fighter(const W2cTurn *turn, W2cFighter *entry, int index, int side)
{
    const W2cSelectedArmy *a = &turn->world->armies[index];
    entry->index = (int16_t)index;
    entry->type = (int8_t)a->type;
    entry->grade = turn->world->strength[(side == 15 ? 8 : side) * 29 + a->type];
    entry->strength = a->strength;
    entry->wounds = entry->alive = 1;
}

static void sort_fighters(const W2cTurn *turn, W2cFighter *roster, int count, int prioritize_flight)
{
    if (prioritize_flight) {
        int has_hero = 0;
        for (int i = 0; i < count; ++i)
            has_hero |= roster[i].type == 28;
        for (int i = 0; has_hero && i < count; ++i) {
            const W2cSelectedArmy *army = &turn->world->armies[roster[i].index];
            if (!(army->flags & 0x1000) && turn->unit_traits[6 * army->type]) {
                roster[i].grade = (int8_t)(roster[i].grade + 80);
                break;
            }
        }
    }
    for (int i = 1; i < count; ++i) {
        W2cFighter fighter = roster[i];
        int j = i;
        while (j && roster[j - 1].grade > fighter.grade) {
            roster[j] = roster[j - 1];
            --j;
        }
        roster[j] = fighter;
    }
}

static BattleBonuses group_bonuses(W2cTurn *t, const W2cFighter *roster, int n, int ground)
{
    BattleBonuses group = {0};
    static const uint8_t natural_command[10] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 3};
    int strongest = 0;
    for (int i = 0; i < n; ++i) {
        uint8_t row[W2C_TYPE_BYTES];
        w2c_armytypeLookup(t->computer->unit_records, roster[i].type, row);
        int terrain = row_word(row + 40 + 2 * ground);
        int penalty = row_word(row + 50);
        int effect = row_word(row + 52);
        if (terrain > group.terrain_bonus)
            group.terrain_bonus = terrain;
        if (penalty < group.enemy_penalty)
            group.enemy_penalty = penalty;
        group.ignore_fort |= effect == 1;
        group.ignore_hero |= effect == 2;
        group.ignore_group |= effect == 3;
        group.fort_bonus |= effect == 4;
        if (roster[i].type == 28) {
            int index = roster[i].index;
            int strength = roster[i].strength + w2c_heroBattleItems(t, index);
            if (strength > strongest)
                strongest = strength > 9 ? 9 : strength;
            group.leadership += w2c_heroCommandItems(t, index);
        }
    }
    group.leadership += natural_command[strongest];
    return group;
}

static void set_strength(W2cTurn *t, W2cFighter *roster, int n, int ground, int bonus, int water)
{
    for (int i = 0; i < n; ++i) {
        if (water && (t->world->armies[roster[i].index].flags & 0x1000)) {
            roster[i].strength = 4;
            roster[i].ship = 1;
            continue;
        }
        uint8_t row[W2C_TYPE_BYTES];
        w2c_armytypeLookup(t->computer->unit_records, roster[i].type, row);
        int items = roster[i].type == 28 ? w2c_heroBattleItems(t, roster[i].index) : 0;
        int strength = (int8_t)(roster[i].strength + bonus + items + row_word(row + 32 + 2 * ground));
        roster[i].strength = (int8_t)(strength < 16 ? strength : 15);
    }
}

static int supported_fighter(const W2cCombat *combat, const W2cSelectedArmy *a, int terrain)
{
    if (a->type != 28)
        return a->type < 28;
    return terrain != 6 && combat->heroes && a->experience >= 0 && a->experience < 40;
}

/* A negative city selects the single contested square instead of a city footprint. */
static int prepare_land_battle(W2cTurn *t, W2cBattle *b, int city)
{
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    W2cCombat *combat = t->computer ? t->computer->combat : NULL;
    if (!combat)
        return 0;
    int side = s->movement->search->current_side;
    uint16_t tile = world->tiles[(unsigned)world->encounter.y * W2C_MAP_WIDTH + world->encounter.x];
    int defender = city >= 0 ? combat->cities[city].owner : (tile >> 8) & 15;
    int terrain = s->movement->map.classes[(uint8_t)tile];
    if (city < 0 && terrain == 10)
        return 0;
    if (!s->leader || defender == side || (defender >= 8 && (city < 0 || defender != 15)))
        return 0;
    memset(b, 0, sizeof(*b));
    int multiple = s->multiple;
    if (s->movement->search->edition == W2C_CLASSIC_111) {
        int count = 0;
        for (int i = 0; i < 8; ++i)
            count += s->armies[i] != NULL;
        multiple = count > 1;
    }
    for (int i = 0; i < (multiple ? 8 : 1); ++i) {
        const W2cSelectedArmy *a = multiple ? s->armies[i] : s->leader;
        if (!a)
            continue;
        if (!supported_fighter(combat, a, terrain))
            return 0;
        add_fighter(t, &b->attackers[b->attacker_count++], (int)(a - world->armies), side);
    }
    W2cPoint p = city >= 0 ? combat->cities[city].position : world->encounter;
    int extent = city >= 0;
    for (int i = world->army_count; i-- > 0;) {
        const W2cSelectedArmy *a = &world->armies[i];
        if (a->owner == side || a->position.x < p.x || a->position.x > p.x + extent || a->position.y < p.y ||
            a->position.y > p.y + extent)
            continue;
        if (!supported_fighter(combat, a, terrain) || a->owner != defender ||
            b->defender_count >= W2C_DEFENDERS)
            return 0;
        add_fighter(t, &b->defenders[b->defender_count++], i, defender);
    }
    /* Victory in a large siege also writes a historical event. */
    if (city < 0 && !b->defender_count)
        return 0;
    if (!combat->heroes && city >= 0 && b->defender_count > 3 && b->attacker_count + b->defender_count > 7)
        return 0;
    int ground = w2c_combatTerrainClass(s->movement, world->encounter);
    int water = terrain == 2 || terrain == 3;
    sort_fighters(t, b->attackers, b->attacker_count, water || terrain == 6);
    sort_fighters(t, b->defenders, b->defender_count, water || terrain == 6);
    BattleBonuses offence = group_bonuses(t, b->attackers, b->attacker_count, ground);
    BattleBonuses defence = group_bonuses(t, b->defenders, b->defender_count, ground);
    int attacking = defence.ignore_group ? 0 : offence.terrain_bonus;
    int defending = offence.ignore_group ? 0 : defence.terrain_bonus;
    if (!defence.ignore_hero)
        attacking += offence.leadership;
    if (!offence.ignore_hero)
        defending += defence.leadership;
    if (s->movement->search->edition != W2C_CLASSIC_102 && offence.fort_bonus && !defence.ignore_fort)
        ++attacking;
    if (!offence.ignore_fort) {
        uint16_t defensive_tile = world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
        int fort = s->movement->search->edition != W2C_CLASSIC_102 && defence.fort_bonus;
        if (ground == 0 || fort) {
            if (defensive_tile & 0x2000)
                fort = 1;
            else if (terrain == 11)
                fort = 2;
            else if (city >= 0)
                fort = t->computer->city_defence[city];
            defending += defender == 15 ? fort / 2 : fort;
        }
    }
    if (attacking > combat->strength_bonus_limit)
        attacking = combat->strength_bonus_limit;
    if (defending > combat->strength_bonus_limit)
        defending = combat->strength_bonus_limit;
    set_strength(t, b->attackers, b->attacker_count, ground, attacking + defence.enemy_penalty, water);
    set_strength(t, b->defenders, b->defender_count, ground, defending + offence.enemy_penalty, water);
    return 1;
}

int w2c_prepareLandBattle(W2cTurn *t, W2cBattle *b, int city)
{
    return prepare_land_battle(t, b, city);
}

int w2c_prepareCityBattle(W2cTurn *t, W2cBattle *b, int city)
{
    return city >= 0 && w2c_prepareLandBattle(t, b, city);
}

int w2c_estimateComputerCityAttackAt(W2cTurn *turn, int city, W2cPoint target)
{
    W2cComputer *ai = turn->computer;
    W2cArmyWorld *world = turn->world;
    const W2cSearch *search = world->selection->movement->search;
    if (!ai->combat)
        return -1;
    int trials = ai->player[search->current_side].settings[0x20 / 2];
    if (trials < 1)
        trials = 1;
    W2cPoint previous = world->encounter;
    world->encounter = target;
    int wins = 0;
    for (int i = 0; i < trials; ++i) {
        W2cBattle battle;
        if (!prepare_land_battle(turn, &battle, city)) {
            world->encounter = previous;
            return -1;
        }
        wins += w2c_resolveBattle(&battle, ai->random, ai->combat->alternate_dice, 0);
    }
    world->encounter = previous;
    return (int)((int32_t)wins * 100 / trials);
}

int w2c_estimateComputerCityAttack(W2cTurn *turn, int city)
{
    return w2c_estimateComputerCityAttackAt(turn, city, turn->world->selection->movement->search->cities[city].position);
}

int w2c_resolveBattle(W2cBattle *b, W2cRandom *random, int alternate, int protected_hero)
{
    int attack = 0, defend = 0;
    b->death_count = 0;
    b->empty_battle = !b->attacker_count || !b->defender_count;
    if (b->empty_battle)
        return 1;
    while (attack < b->attacker_count && defend < b->defender_count) {
        W2cFighter *a = &b->attackers[attack], *d = &b->defenders[defend];
        int a_strength = a->strength > 0 ? a->strength : 1;
        int d_strength = d->strength > 0 ? d->strength : 1;
        int dead = 0;
        for (uint16_t rolls = 0; !dead; ++rolls) {
            int defender_roll = w2c_dice(random, 1, alternate ? 24 : 20, 0);
            int attacker_roll = w2c_dice(random, 1, alternate ? 24 : 20, 0);
            if ((int16_t)rolls > 10000) {
                defender_roll = 0;
                attacker_roll = 100;
            }
            int defender_hit = defender_roll <= d_strength;
            int attacker_hit = attacker_roll <= a_strength;
            if (attacker_hit == defender_hit)
                continue;
            if (attacker_hit) {
                if (--d->wounds < 0) {
                    d->alive = 0;
                    ++defend;
                    dead = 1;
                    b->death_order[b->death_count++] = 0;
                }
            } else if (!(protected_hero && a->type == 28) && --a->wounds < 0) {
                a->alive = 0;
                ++attack;
                dead = 1;
                b->death_order[b->death_count++] = 1;
            }
        }
    }
    return defend == b->defender_count;
}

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

static int w2c_enterLandBattle(W2cTurn *t, const W2cBattle *battle)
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

static void add_counter(int16_t *counter, int amount)
{
    *counter = (int16_t)((uint16_t)*counter + (uint16_t)amount);
}

static void count_roster_losses(W2cTurn *t, const W2cFighter *roster, int n, int victim, int opponent)
{
    if (victim == 15)
        return;
    W2cCombat *combat = t->computer->combat;
    for (int i = 0; i < n; ++i) {
        if (roster[i].alive)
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
}

static void w2c_recordBattleLosses(W2cTurn *t, const W2cBattle *battle, int side, int defender)
{
    count_roster_losses(t, battle->attackers, battle->attacker_count, side, defender);
    count_roster_losses(t, battle->defenders, battle->defender_count, defender, side);
    const W2cFighter *losers = t->computer->combat->attacker_won ? battle->defenders : battle->attackers;
    int count = t->computer->combat->attacker_won ? battle->defender_count : battle->attacker_count;
    int victim = t->computer->combat->attacker_won ? defender : side;
    int opponent = t->computer->combat->attacker_won ? side : defender;
    if (victim == 15)
        return;
    for (int i = 0; i < count; ++i) {
        if (losers[i].type != 28)
            continue;
        w2c_listHeroInventory(t, losers[i].index, 0);
        for (int j = 0; j < t->economy.carried_count; ++j) {
            if (t->economy.carried[j] >= 8)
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
    int slot = event[0];
    if (slot < 2)
        ++event[0];
    else {
        slot = event[1] <= event[2];
        if (event[1 + slot] <= priority)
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

static void w2c_recordDefenderBattle(W2cTurn *t, const W2cBattle *battle, int side, int defender, int city)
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

static void w2c_applyBattleOutcome(W2cTurn *t, const W2cBattle *battle, int city, int defender, int fortified)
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
    w->tiles[index] = (w->tiles[index] & 0xf0ffu) | ((combat->attacker_won ? side : defender) << 8);
    if (fortified && combat->attacker_won)
        w->tiles[index] &= (uint16_t)~0x2000u;
    if (city >= 0 && combat->attacker_won)
        capture_city(t, city, side);
    else if (combat->attacker_won)
        w2c_revealComputerSearchStep(t, combat->contact);
    else
        w2c_refreshMapOwners(w);
}

static void w2c_checkRegularMedals(W2cTurn *t, const W2cBattle *battle)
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

static void declare_city_war(W2cTurn *t, int side, int defender)
{
    uint8_t *relation = &t->diplomacy[8 * side + defender];
    int previous = *relation & 3;
    if (previous == 2)
        return;
    if (previous < 2) {
        int penalty = previous ? 10 + w2c_dice(t->computer->random, 1, 15, 0)
                               : 100 + w2c_dice(t->computer->random, 1, 100, 0);
        add_counter(&t->diplomacy_score[side], penalty);
    }
    *relation = (*relation & 0xf0) | 10;
    relation = &t->diplomacy[8 * defender + side];
    *relation = (*relation & 0xf0) | 10;
    w2c_recordBattleHistory(t, side, 8, side, defender, "");
}

static int fight_land(W2cTurn *t, int city, int human, int entry_cost)
{
    W2cBattle battle;
    if (!w2c_prepareLandBattle(t, &battle, city))
        return 0;
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    W2cCombat *combat = t->computer->combat;
    if (human)
        combat->entry_cost = (int16_t)entry_cost;
    int side = s->movement->search->current_side;
    combat->last_army = (int16_t)(s->leader - w->armies);
    combat->last_city = (int16_t)city;
    combat->contact = w->encounter;
    ++combat->battle_number;
    unsigned square = (unsigned)w->encounter.y * W2C_MAP_WIDTH + w->encounter.x;
    int defender = city >= 0 ? combat->cities[city].owner : (w->tiles[square] >> 8) & 15;
    if (city >= 0) {
        if (!human && defender < 8 && t->world_map && t->world_map->diplomacy_enabled)
            declare_city_war(t, side, defender);
        t->production[city].active |= (uint8_t)(1u << side);
    }
    if (s->movement->search->edition == W2C_CLASSIC_111)
        s->multiple = battle.attacker_count > 1;
    if (w2c_enterLandBattle(t, &battle) && human)
        w2c_prepareLandBattle(t, &battle, city);
    /* Unoccupied roster entries retain the last battle's type bytes in DOS. */
    for (int i = 0; i < battle.attacker_count; ++i)
        combat->roster_types[i] = (uint8_t)battle.attackers[i].type;
    for (int i = 0; i < battle.defender_count; ++i)
        combat->roster_types[W2C_ATTACKERS+i] = (uint8_t)battle.defenders[i].type;
    W2cPoint site = city >= 0 ? combat->cities[city].position : combat->contact;
    int fortified = w->tiles[(unsigned)site.y * W2C_MAP_WIDTH + site.x] & 0x2000;
    combat->attacker_won =
        (int16_t)w2c_resolveBattle(&battle, t->computer->random, combat->alternate_dice, 0);
    w2c_recordDefenderBattle(t, &battle, side, defender, city);
    if (human)
        w2c_refreshMapOwners(w);
    w2c_applyBattleOutcome(t, &battle, city, defender, fortified);
    if (human && combat->attacker_won) {
        int16_t count;
        w->tiles[(unsigned)w->encounter.y * W2C_MAP_WIDTH + w->encounter.x] |= 0x1000;
        W2cSelectedArmy *leader = w2c_armiesAtTile(w, w->encounter, &count);
        if (leader)
            w2c_selectArmyGroup(t, leader);
    }
    if (combat->attacker_won)
        w2c_checkRegularMedals(t, &battle);
    w2c_checkBattleQuest(t, &battle, defender);
    if (!human) {
        w2c_refreshMapOwners(w);
        if (t->service)
            t->service(t, W2C_SHOW_COMPUTER_BATTLE, 0);
    }
    return 1;
}

int w2c_fightComputerFieldArmy(W2cTurn *t)
{
    if (!fight_land(t, -1, 0, 0))
        return -1;
    int survivors = t->world->group_count;
    if (survivors)
        w2c_stackMovementMode(t);
    return survivors;
}

static void follow_attacking_army(W2cTurn *t, W2cPoint from, W2cPoint to)
{
    W2cPoint *center = &t->world_map->viewport;
    W2cPoint *origin = &t->world->selection->viewport;
    int right = center->x + 4, bottom = center->y + 4;
    if (right > W2C_MAP_WIDTH)
        right = W2C_MAP_WIDTH;
    if (bottom > W2C_MAP_HEIGHT)
        bottom = W2C_MAP_HEIGHT;
    if (from.x > origin->x && from.x < right && from.y > origin->y && from.y < bottom) {
        int dx = to.x > from.x && center->x + 1 < to.x && right < W2C_MAP_WIDTH - 1 ? 1
                 : to.x < from.x && to.x < center->x && origin->x > 0               ? -1
                                                                                    : 0;
        int dy = to.y > from.y && center->y + 1 < to.y && bottom < W2C_MAP_HEIGHT - 1 ? 1
                 : to.y < from.y && to.y < center->y && origin->y > 0                 ? -1
                                                                                      : 0;
        center->x += dx;
        center->y += dy;
        origin->x += dx;
        origin->y += dy;
    } else {
        *center = from;
        origin->x = from.x < 4 ? 0 : from.x - 4;
        origin->y = from.y < 4 ? 0 : from.y - 4;
    }
}

static int w2c_attackHumanLand(W2cTurn *t, int field)
{
    W2cSelection *s = t->world->selection;
    if (!s->leader || !t->computer || !t->computer->combat)
        return 0;
    W2cPoint encounter = t->world->encounter;
    int city = w2c_getCityAt(t, encounter);
    if (field ? city >= 0 : city < 0)
        return 0;
    unsigned index = (unsigned)encounter.y * W2C_MAP_WIDTH + encounter.x;
    int ground = s->movement->map.classes[(uint8_t)t->world->tiles[index]];
    int cost = s->movement->map.move_cost[ground];
    int points = s->multiple ? s->group_movement_points : s->leader->movement_points;
    int owner = (t->world->tiles[index] >> 8) & 15;
    int side = s->movement->search->current_side;
    if (owner == side)
        return 0;
    if (owner < 8 && t->world_map->diplomacy_enabled) {
        int relation = t->diplomacy[side * 8 + owner] & 3;
        if (!relation || (city > 0 && relation == 1))
            return 0;
    }
    if (field) {
        if (owner >= 8 || !(t->world->tiles[index] & 0x1000) || ground == 10)
            return 0;
    }
    if ((!field && ground != 10) || points < 1 ||
        (s->status != 2 && cost < 1 && !(s->movement->search->visibility[index] & 31)))
        return 0;
    W2cPoint from = s->leader->position;
    if (!fight_land(t, city, 1, cost < 2 ? 2 : cost))
        return 0;
    t->computer->combat->capture_pending = !field && t->computer->combat->attacker_won;
    t->stop_after_computer = t->computer->combat->capture_pending;
    follow_attacking_army(t, from, encounter);
    return 1;
}

int w2c_attackNeutralCity(W2cTurn *t)
{
    int city = w2c_getCityAt(t, t->world->encounter);
    return city >= 0 && t->world->selection->movement->search->cities[city].owner == 15 && w2c_attackCity(t);
}

int w2c_attackCity(W2cTurn *t)
{
    return w2c_attackHumanLand(t, 0);
}

int w2c_attackHostileArmy(W2cTurn *t)
{
    return w2c_attackHumanLand(t, 1);
}

int w2c_fightComputerCity(W2cTurn *t, int city)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    const W2cSearch *map = s->movement->search;
    int side = map->current_side;
    if (city < 0 || city >= map->city_count || w2c_getCityAt(t, w->encounter) != city)
        return 0;
    int previous = map->cities[city].owner;
    if (!fight_land(t, city, 0, 0))
        return 0;
    if (previous == 15 && map->cities[city].owner == side)
        t->computer->player[side].role[city] = 1;
    for (int i = 0; i < w->group_count; ++i) {
        s->armies[i]->orders &= 0xf0;
        s->armies[i]->vector &= 1;
    }
    return 1;
}
