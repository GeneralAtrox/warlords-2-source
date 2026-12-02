#include "combat.h"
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
    int terrain_bonus, enemy_penalty, ignore_fort, ignore_group, fort_bonus;
} BattleBonuses;

static void add_fighter(const W2cTurn *turn, W2cFighter *roster, int count, int index, int side)
{
    const W2cSelectedArmy *a = &turn->world->armies[index];
    W2cFighter entry;
    entry.index = (int16_t)index;
    entry.type = (int8_t)a->type;
    entry.grade = turn->world->strength[(side == 15 ? 8 : side) * 29 + a->type];
    entry.strength = a->strength;
    entry.wounds = entry.alive = 1;
    while (count && roster[count - 1].grade > entry.grade) {
        roster[count] = roster[count - 1];
        --count;
    }
    roster[count] = entry;
}

static BattleBonuses group_bonuses(const W2cTurn *t, const W2cFighter *roster, int n, int ground)
{
    BattleBonuses group = {0};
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
        group.ignore_group |= effect == 3;
        group.fort_bonus |= effect == 4;
    }
    return group;
}

static void set_strength(const W2cTurn *t, W2cFighter *roster, int n, int ground, int bonus)
{
    for (int i = 0; i < n; ++i) {
        uint8_t row[W2C_TYPE_BYTES];
        w2c_armytypeLookup(t->computer->unit_records, roster[i].type, row);
        int strength = (int8_t)(roster[i].strength + bonus + row_word(row + 32 + 2 * ground));
        roster[i].strength = (int8_t)(strength < 16 ? strength : 15);
    }
}

/* Regular land armies in a visible, intact neutral city. Heroes require carried
 * item and command calculations; later aftermath also checks active quests. */
int w2c_prepareCityBattle(W2cTurn *t, W2cBattle *b, int city)
{
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    W2cCombat *combat = t->computer->combat;
    int side = s->movement->search->current_side;
    if (!combat || !s->leader || t->selected_hero || s->movement->search->hidden_map ||
        combat->cities[city].owner != 15 || t->computer->quest_active[side] ||
        world->tiles[(unsigned)world->encounter.y * W2C_MAP_WIDTH + world->encounter.x] & 0x2000)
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
        if (a->type >= 28)
            return 0;
        add_fighter(t, b->attackers, b->attacker_count++, (int)(a - world->armies), side);
    }
    W2cPoint p = combat->cities[city].position;
    for (int i = world->army_count; i-- > 0;) {
        const W2cSelectedArmy *a = &world->armies[i];
        if (a->owner == side || a->position.x < p.x || a->position.x > p.x + 1 || a->position.y < p.y ||
            a->position.y > p.y + 1)
            continue;
        if (a->type >= 28 || a->owner != 15 || b->defender_count >= W2C_DEFENDERS)
            return 0;
        add_fighter(t, b->defenders, b->defender_count++, i, 15);
    }
    /* Victory in a large siege also writes a historical event. */
    if (b->defender_count > 3 && b->attacker_count + b->defender_count > 7)
        return 0;
    int ground = w2c_combatTerrainClass(s->movement, world->encounter);
    BattleBonuses offence = group_bonuses(t, b->attackers, b->attacker_count, ground);
    BattleBonuses defence = group_bonuses(t, b->defenders, b->defender_count, ground);
    int attacking = defence.ignore_group ? 0 : offence.terrain_bonus;
    int defending = offence.ignore_group ? 0 : defence.terrain_bonus;
    if (s->movement->search->edition != W2C_CLASSIC_102 && offence.fort_bonus && !defence.ignore_fort)
        ++attacking;
    if (ground == 0 && !offence.ignore_fort)
        defending += t->computer->city_defence[city] / 2;
    if (attacking > combat->strength_bonus_limit)
        attacking = combat->strength_bonus_limit;
    if (defending > combat->strength_bonus_limit)
        defending = combat->strength_bonus_limit;
    set_strength(t, b->attackers, b->attacker_count, ground, attacking + defence.enemy_penalty);
    set_strength(t, b->defenders, b->defender_count, ground, defending + offence.enemy_penalty);
    return 1;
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
    c->owner = (uint8_t)side;
    q->active = 0;
    q->remaining = 0;
    q->vectoring = 0;
    w2c_setCityTiles(t->world, c->position, side);
    for (int y = c->position.y; y <= c->position.y + 1; ++y)
        for (int x = c->position.x; x <= c->position.x + 1; ++x) {
            uint16_t *word = &t->world->tiles[(unsigned)y * W2C_MAP_WIDTH + x];
            *word = (*word & 0xe0ffu) | ((uint16_t)side << 8);
        }
    w2c_setTerrain(t->world->selection->movement, (int16_t)side, 1);
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner == 15 && a->position.x == -1 && (a->orders & 15) == 1 && a->vector >> 1 == city)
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

static void w2c_enterCityBattle(W2cTurn *t, const W2cBattle *battle)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    W2cCombat *combat = t->computer->combat;
    if (s->multiple)
        s->group_movement_points = s->group_movement_points < combat->entry_cost
                                       ? 0
                                       : (int16_t)(s->group_movement_points - combat->entry_cost);
    for (int i = 0; i < battle->attacker_count; ++i) {
        W2cSelectedArmy *a = &w->armies[battle->attackers[i].index];
        a->position = combat->contact;
        a->destination.x = a->destination.y = -1;
        a->movement_points =
            a->movement_points < combat->entry_cost ? 0 : (int8_t)(a->movement_points - combat->entry_cost);
    }
}

static void w2c_recordNeutralLosses(W2cTurn *t, const W2cBattle *battle, int side)
{
    W2cCombat *combat = t->computer->combat;
    for (int i = 0; i < battle->attacker_count; ++i) {
        const W2cFighter *a = &battle->attackers[i];
        if (!a->alive) {
            int type = t->unit_traits[a->type * 6 + 4] ? 1 : 0;
            int16_t *losses = &combat->losses[side][side][type];
            *losses = (int16_t)((uint16_t)*losses + 1);
        }
    }
}

static void w2c_applyNeutralBattleOutcome(W2cTurn *t, const W2cBattle *battle, int city)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    W2cCombat *combat = t->computer->combat;
    int side = s->movement->search->current_side;
    w2c_recordNeutralLosses(t, battle, side);
    combat->attacker_losses = combat->defender_losses = 0;
    memset(s->armies, 0, sizeof(s->armies));
    w->group_count = 0;
    for (int i = 0; i < battle->attacker_count; ++i) {
        W2cSelectedArmy *a = &w->armies[battle->attackers[i].index];
        if (battle->attackers[i].alive)
            s->armies[w->group_count++] = a;
        else {
            w2c_releaseArmy(a);
            ++combat->attacker_losses;
        }
    }
    s->leader = s->armies[0];
    for (int i = 0; i < battle->defender_count; ++i) {
        if (!battle->defenders[i].alive) {
            w2c_releaseArmy(&w->armies[battle->defenders[i].index]);
            ++combat->defender_losses;
        }
    }
    w2c_countCitiesOwned(t);
    w2c_computeUpkeep(t);
    w2c_recalcIncome(t);
    if (combat->attacker_won)
        capture_city(t, city, side);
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
        regular += !t->unit_traits[s->armies[i]->type * 6 + 4];
        embarked |= s->armies[i]->flags & 0x1000;
    }
    if (eligible && regular && !embarked)
        w2c_dice(t->computer->random, 1, 100, 0);
}

static int fight_city(W2cTurn *t, int city, int human, int entry_cost)
{
    W2cBattle battle;
    if (!w2c_prepareCityBattle(t, &battle, city))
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
    t->production[city].active |= (uint8_t)(1u << side);
    if (s->movement->search->edition == W2C_CLASSIC_111)
        s->multiple = battle.attacker_count > 1;
    w2c_enterCityBattle(t, &battle);
    combat->attacker_won =
        (int16_t)w2c_resolveBattle(&battle, t->computer->random, combat->alternate_dice, 0);
    if (human)
        w2c_refreshMapOwners(w);
    w2c_applyNeutralBattleOutcome(t, &battle, city);
    if (human && combat->attacker_won) {
        int16_t count;
        w->tiles[(unsigned)w->encounter.y * W2C_MAP_WIDTH + w->encounter.x] |= 0x1000;
        W2cSelectedArmy *leader = w2c_armiesAtTile(w, w->encounter, &count);
        if (leader)
            w2c_selectArmyGroup(t, leader);
    }
    if (combat->attacker_won)
        w2c_checkRegularMedals(t, &battle);
    if (!human)
        w2c_refreshMapOwners(w);
    return 1;
}

static int w2c_fightNeutralCity(W2cTurn *t, int city)
{
    return fight_city(t, city, 0, 0);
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

int w2c_attackNeutralCity(W2cTurn *t)
{
    W2cSelection *s = t->world->selection;
    if (!s->leader || !t->computer || !t->computer->combat)
        return 0;
    W2cPoint encounter = t->world->encounter;
    int city = w2c_getCityAt(t, encounter);
    if (city < 0 || s->movement->search->cities[city].owner != 15)
        return 0;
    unsigned index = (unsigned)encounter.y * W2C_MAP_WIDTH + encounter.x;
    int ground = s->movement->map.classes[(uint8_t)t->world->tiles[index]];
    int cost = s->movement->map.move_cost[ground];
    int points = s->multiple ? s->group_movement_points : s->leader->movement_points;
    if (ground != 10 || points < 1 ||
        (s->status != 2 && cost < 1 && !(s->movement->search->visibility[index] & 31)))
        return 0;
    W2cPoint from = s->leader->position;
    if (!fight_city(t, city, 1, cost < 2 ? 2 : cost))
        return 0;
    t->computer->combat->capture_pending = t->computer->combat->attacker_won;
    t->stop_after_computer = t->computer->combat->capture_pending;
    follow_attacking_army(t, from, encounter);
    return 1;
}

int w2c_enterOrAttackNeutralCity(W2cTurn *t, int city)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    int side = s->movement->search->current_side;
    if (w2c_getCityAt(t, w->encounter) != city || !w2c_fightNeutralCity(t, city))
        return 0;
    if (t->computer->combat->cities[city].owner == side)
        t->computer->player[side].role[city] = 1;
    for (int i = 0; i < w->group_count; ++i) {
        s->armies[i]->orders &= 0xf0;
        s->armies[i]->vector &= 1;
    }
    return 1;
}
