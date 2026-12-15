#include "combat.h"
#include "sites.h"
#include "hero_inventory.h"
#include "quests.h"
#include <string.h>
#include "combat_local.h"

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
