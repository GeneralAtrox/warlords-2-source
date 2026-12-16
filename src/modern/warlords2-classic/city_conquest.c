#include "city_conquest.h"
#include "quests.h"

static int16_t pillage_value(const W2cTurn *t, int type)
{
    uint8_t row[W2C_TYPE_BYTES];
    w2c_armytypeLookup(t->computer->unit_records, (int16_t)type, row);
    int16_t price = (int16_t)((uint16_t)row[30] | (uint16_t)row[31] << 8);
    int16_t magnitude = price < 0 ? (int16_t)(0u - (uint16_t)price) : price;
    return (int16_t)(magnitude / 2);
}

int16_t w2c_cityPillageValue(const W2cTurn *t, int city)
{
    const W2cCityProduction *q = &t->production[city];
    int count = w2c_cityProductionCount(q);
    return count > 0 ? pillage_value(t, q->units[count - 1]) : 0;
}

int16_t w2c_citySackValue(const W2cTurn *t, int city)
{
    const W2cCityProduction *q = &t->production[city];
    int count = w2c_cityProductionCount(q);
    int16_t gold = 0;
    for (int i = 1; i < count; ++i)
        gold = (int16_t)((uint16_t)gold + (uint16_t)pillage_value(t, q->units[i]));
    return gold;
}

void w2c_makeCityRuins(W2cTurn *t, int city)
{
    W2cCity *c = &t->computer->combat->cities[city];
    uint16_t art = (uint16_t)(0xa0 + 2 * c->owner);
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) {
            unsigned index = (unsigned)(c->position.y + y) * W2C_MAP_WIDTH + c->position.x + x;
            t->world->tiles[index] = (t->world->tiles[index] & 0xff00) | (uint16_t)(art + 16 * y + x);
        }
    c->owner = t->world_map->region[city] = 15;
    t->production[city].vectoring = 0;
    for (int i = 0; i < t->world->selection->movement->search->city_count; ++i) {
        W2cCityProduction *q = &t->production[i];
        if (q->vectoring && q->vector_target.x == c->position.x && q->vector_target.y == c->position.y) {
            q->current = -1;
            q->vectoring = q->remaining = 0;
            q->vector_target.x = q->vector_target.y = 0;
        }
    }
}

static void pay_loot(W2cTurn *t, int side, int16_t gold)
{
    t->gold[side] = (int16_t)((uint16_t)t->gold[side] + (uint16_t)gold);
}

/* The capture menu's handlers cap the treasury at 30,000 in 1.11. */
static void pay_capture_loot(W2cTurn *t, int side, int16_t gold)
{
    int32_t total = (int32_t)t->gold[side] + gold;
    if (t->world->selection->movement->search->edition == W2C_CLASSIC_111 && total > 30000)
        total = 30000;
    t->gold[side] = (int16_t)(uint16_t)total;
}

static void change_diplomacy(W2cTurn *t, int side, int faces, int extra)
{
    int penalty = w2c_dice(t->computer->random, 1, (int16_t)faces, 0) + extra;
    t->diplomacy_score[side] = (int16_t)((uint16_t)t->diplomacy_score[side] + (uint16_t)penalty);
}

static int current_side(const W2cTurn *t)
{
    return t->world->selection->movement->search->current_side;
}

/* One unit leaves production slot `slot` for the loot list (take_unit of 63fa:0886 and 63fa:0941). */
static void take_unit(W2cTurn *t, int city, int slot)
{
    W2cLoot *loot = &t->computer->combat->loot;
    W2cCityProduction *q = &t->production[city];
    int16_t value = pillage_value(t, q->units[slot]);
    loot->unit[loot->count] = q->units[slot];
    loot->value[loot->count] = value;
    loot->total = (int16_t)((uint16_t)loot->total + (uint16_t)value);
    ++loot->count;
    q->units[slot] = -1;
}

/* 63fa:0941 (city_apply_sack): the loot list is cleared with slot 1 as its first; the production units after the
   first are taken; the defence is worked out again when any was. */
void w2c_cityApplySack(W2cTurn *t, int city)
{
    W2cLoot *loot = &t->computer->combat->loot;
    W2cCityProduction *q = &t->production[city];
    int count = w2c_cityProductionCount(q);
    loot->count = loot->total = 0;
    loot->first = 1;
    if (count <= 1)
        return;
    for (int i = 1; i < count; ++i)
        take_unit(t, city, i);
    t->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
}

/* 63fa:0886 (city_apply_pillage): the loot list is cleared; the last production unit is taken and the defence
   worked out again; nothing more happens when the city has none. */
void w2c_cityApplyPillage(W2cTurn *t, int city)
{
    W2cLoot *loot = &t->computer->combat->loot;
    W2cCityProduction *q = &t->production[city];
    int count = w2c_cityProductionCount(q);
    loot->count = loot->total = 0;
    if (count < 1)
        return;
    loot->first = (int16_t)(count - 1);
    take_unit(t, city, count - 1);
    t->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
}

/* 63fa:035e (1.11 662e:036e), the capture menu's sack: the units after the first are taken, their value paid
   (capped at 30,000 in 1.11), a human's capture closed (after the loot dialog, which is the screen's), 1d10 + 5
   added to the political score and the gold quest checked. Returns the value. */
int16_t w2c_sackCity(W2cTurn *t, int city)
{
    int side = current_side(t);
    int16_t gold = w2c_citySackValue(t, city);
    w2c_cityApplySack(t, city);
    pay_capture_loot(t, side, gold);
    if (!t->levels[side]) /* a human's loot dialog closes the capture */
        t->computer->combat->capture_pending = 0;
    change_diplomacy(t, side, 10, 5);
    w2c_checkQuest(t, W2C_QUEST_PILLAGE, city, gold);
    return gold;
}

/* 63fa:046b (1.11 662e:04b8), the capture menu's pillage: the last unit's value is paid and the unit taken, a
   human's capture closed, 1d5 added to the political score and the gold quest checked. Returns the value. */
int16_t w2c_pillageCity(W2cTurn *t, int city)
{
    int side = current_side(t);
    int16_t gold = w2c_cityPillageValue(t, city);
    pay_capture_loot(t, side, gold);
    w2c_cityApplyPillage(t, city);
    if (!t->levels[side])
        t->computer->combat->capture_pending = 0;
    change_diplomacy(t, side, 5, 0);
    w2c_checkQuest(t, W2C_QUEST_PILLAGE, city, gold);
    return gold;
}

/* The 1.11 computer's leave to loot: not a cautious player (2), or the city's region is a human's, or a 1d2-1 roll
   and value at least `least`. The roll is always made. */
static int may_loot(W2cTurn *t, int city, int side, int16_t value, int16_t least)
{
    int region = t->world_map->region[city];
    int free_to_loot = t->computer->personality[side] != 2 || (region < 8 && !t->levels[region]);
    return (w2c_dice(t->computer->random, 1, 2, -1) && value >= least) || free_to_loot;
}

/* 563e:1a2a (1.11 57cb:1af5), a computer pillage: with a nonzero value (and, in 1.11, leave to loot), the gold is
   paid, the last unit taken and 1d5 added to the political score. */
void w2c_computerPillageCity(W2cTurn *t, int city)
{
    int side = current_side(t);
    int16_t value = w2c_cityPillageValue(t, city);
    if (t->world->selection->movement->search->edition == W2C_CLASSIC_111 && !may_loot(t, city, side, value, 300))
        return;
    if (!value)
        return;
    pay_loot(t, side, value);
    w2c_cityApplyPillage(t, city);
    change_diplomacy(t, side, 5, 0);
}

/* 563e:199c (1.11 57cb:19ea), a computer sack: (in 1.11 only with leave to loot) a city worth nothing is pillaged
   instead; otherwise the units after the first are taken, 1d10 + 5 added to the political score and the gold paid. */
void w2c_computerSackCity(W2cTurn *t, int city)
{
    int side = current_side(t);
    int16_t value = w2c_citySackValue(t, city);
    if (t->world->selection->movement->search->edition == W2C_CLASSIC_111 && !may_loot(t, city, side, value, 900))
        return;
    if (!value) {
        w2c_computerPillageCity(t, city);
        return;
    }
    w2c_cityApplySack(t, city);
    change_diplomacy(t, side, 10, 5);
    pay_loot(t, side, value);
}

static int w2c_razeCity(W2cTurn *t, int city, int side)
{
    if (!t->computer->combat->allow_raze)
        return 0;
    w2c_makeCityRuins(t, city);
    change_diplomacy(t, side, 15, 10);
    return 1;
}

int w2c_finishConquest(W2cTurn *t, int city, W2cConquest decision)
{
    W2cCombat *combat = t->computer->combat;
    int side = t->world->selection->movement->search->current_side;
    if (!combat->capture_pending || combat->last_city != city || combat->cities[city].owner != side)
        return 0;
    if (decision < W2C_OCCUPY || decision > W2C_RAZE)
        return 0;
    /* The menu offers no loot of nothing. */
    if ((decision == W2C_PILLAGE && !w2c_cityPillageValue(t, city)) ||
        (decision == W2C_SACK && !w2c_citySackValue(t, city)) ||
        (decision == W2C_RAZE && !w2c_razeCity(t, city, side)))
        return 0;
    if (decision == W2C_PILLAGE)
        w2c_pillageCity(t, city);
    else if (decision == W2C_SACK)
        w2c_sackCity(t, city);
    combat->capture_pending = 0;
    t->stop_after_computer = 0;
    if (decision == W2C_RAZE || decision == W2C_OCCUPY)
        w2c_checkQuest(t, decision == W2C_RAZE ? W2C_QUEST_RAZED : W2C_QUEST_OCCUPIED, city, 0);
    return 1;
}

/* 563e:1864 (1.11 57cb:1884), a computer raze. Unless `any_neighbours`, a city with three or more of its neighbours
   (cost under 45) already ours is kept. A sack value under 400 (1.11: under 900, and only where razing is allowed) turns
   it into ruins with 1d15 + 10 on the political score and returns 1; otherwise it is sacked (563e:199c) and kept. The
   rescan for the next target (623c:1851) is the caller's. */
int w2c_computerRazeCity(W2cTurn *t, int city, int any_neighbours)
{
    const W2cSearch *map = t->world->selection->movement->search;
    int side = map->current_side, late = map->edition == W2C_CLASSIC_111;
    int16_t value = w2c_citySackValue(t, city);
    if (!any_neighbours) {
        int ours = 0;
        for (int i = 0; i < 6; ++i) {
            int other = t->world_map->neighbour[city][i];
            if (other != 0xff && map->cities[other].owner == side && t->world_map->cost[city][i] < 45)
                ++ours;
        }
        if (ours > 2)
            return 0;
    }
    if (value < (late ? 900 : 400) && (!late || t->computer->combat->allow_raze)) {
        w2c_makeCityRuins(t, city);
        change_diplomacy(t, side, 15, 10);
        return 1;
    }
    w2c_computerSackCity(t, city);
    return 0;
}

/* The looting choice of 563e:0f1b once a plan's city has fallen: none at the capitol; a raze plan (flag 1) with two
   or more objectives razes (563e:1864), else flag 2 sacks and flag 4 pillages. */
W2cAssaultConquest w2c_assaultConquest(W2cTurn *t, int city, int flags, int objectives)
{
    const W2cSearch *map = t->world->selection->movement->search;
    int side = map->current_side;
    W2cPoint point = map->cities[city].position, capitol = t->capitol[side];
    if (point.x == capitol.x && point.y == capitol.y)
        return W2C_ASSAULT_OCCUPIED;
    if (objectives >= 2 && (flags & 1))
        return w2c_computerRazeCity(t, city, 0) ? W2C_ASSAULT_RAZED : W2C_ASSAULT_RETAINED;
    if (flags & 2)
        w2c_computerSackCity(t, city);
    else if (flags & 4)
        w2c_computerPillageCity(t, city);
    return W2C_ASSAULT_OCCUPIED;
}

int w2c_computerConquest(W2cTurn *t, int city, int previous_owner)
{
    const W2cSearch *map = t->world->selection->movement->search;
    int side = map->current_side;
    const W2cAIPlayer *strategy = &t->computer->player[side];
    if (previous_owner >= 8 || t->levels[previous_owner] || !t->levels[side] ||
        !strategy->settings[0x42 / 2] || w2c_gameTurn(t) >= 10 || strategy->settings[0x46 / 2] == city)
        return 0;

    int late = map->edition == W2C_CLASSIC_111;
    int16_t value = w2c_citySackValue(t, city);
    if (value < 200) {
        int allies = 0;
        for (int i = 0; i < 6; ++i) {
            int neighbour = t->world_map->neighbour[city][i];
            if (neighbour < map->city_count && map->cities[neighbour].owner == side &&
                t->world_map->cost[city][i] < 45)
                ++allies;
        }
        if (allies > 2)
            return 0;
        if (!late || t->computer->combat->allow_raze)
            return w2c_razeCity(t, city, side);
    }
    w2c_computerSackCity(t, city);
    return 0;
}
