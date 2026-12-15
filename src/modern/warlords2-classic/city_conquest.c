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

static void pay_loot(W2cTurn *t, int side, int16_t gold, int computer)
{
    int32_t total = (int32_t)t->gold[side] + gold;
    if (!computer && t->world->selection->movement->search->edition == W2C_CLASSIC_111 && total > 30000)
        total = 30000;
    t->gold[side] = (int16_t)(uint16_t)total;
}

static void change_diplomacy(W2cTurn *t, int side, int faces, int extra)
{
    int penalty = w2c_dice(t->computer->random, 1, (int16_t)faces, 0) + extra;
    t->diplomacy_score[side] = (int16_t)((uint16_t)t->diplomacy_score[side] + (uint16_t)penalty);
}

static int w2c_pillageCity(W2cTurn *t, int city, int side, int16_t gold, int computer)
{
    if (!gold)
        return 0;
    pay_loot(t, side, gold, computer);
    W2cCityProduction *q = &t->production[city];
    q->units[w2c_cityProductionCount(q) - 1] = -1;
    t->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
    change_diplomacy(t, side, 5, 0);
    return 1;
}

static int w2c_sackCity(W2cTurn *t, int city, int side, int16_t gold, int computer)
{
    if (!gold)
        return 0;
    W2cCityProduction *q = &t->production[city];
    int count = w2c_cityProductionCount(q);
    for (int i = 1; i < count; ++i)
        q->units[i] = -1;
    t->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
    pay_loot(t, side, gold, computer);
    change_diplomacy(t, side, 10, 5);
    return 1;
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
    int16_t gold = 0;
    if (decision == W2C_PILLAGE)
        gold = w2c_cityPillageValue(t, city);
    else if (decision == W2C_SACK)
        gold = w2c_citySackValue(t, city);
    if ((decision == W2C_PILLAGE && !w2c_pillageCity(t, city, side, gold, 0)) ||
        (decision == W2C_SACK && !w2c_sackCity(t, city, side, gold, 0)) ||
        (decision == W2C_RAZE && !w2c_razeCity(t, city, side)) || decision < W2C_OCCUPY ||
        decision > W2C_RAZE)
        return 0;
    combat->capture_pending = 0;
    t->stop_after_computer = 0;
    if (decision == W2C_PILLAGE || decision == W2C_SACK)
        w2c_checkQuest(t, W2C_QUEST_PILLAGE, city, gold);
    else
        w2c_checkQuest(t, decision == W2C_RAZE ? W2C_QUEST_RAZED : W2C_QUEST_OCCUPIED, city, 0);
    return 1;
}

W2cAssaultConquest w2c_assaultConquest(W2cTurn *t, int city, int flags, int objectives)
{
    const W2cSearch *map = t->world->selection->movement->search;
    int side = map->current_side;
    W2cPoint point = map->cities[city].position, capitol = t->capitol[side];
    if (point.x == capitol.x && point.y == capitol.y)
        return W2C_ASSAULT_OCCUPIED;
    int late = map->edition == W2C_CLASSIC_111;
    int raze = objectives >= 2 && (flags & 1), pillage = flags & 4;
    if (raze) {
        int neighbors = 0;
        for (int i = 0; i < 6; ++i) {
            int other = t->world_map->neighbour[city][i];
            if (other < map->city_count && map->cities[other].owner == side && t->world_map->cost[city][i] < 45)
                ++neighbors;
        }
        if (neighbors > 2)
            return W2C_ASSAULT_RETAINED;
        if (w2c_citySackValue(t, city) < (late ? 900 : 400) && (!late || t->computer->combat->allow_raze)) {
            w2c_makeCityRuins(t, city);
            change_diplomacy(t, side, 15, 10);
            return W2C_ASSAULT_RAZED;
        }
    }
    int region = t->world_map->region[city];
    int free_to_loot = t->computer->personality[side] != 2 || (region < 8 && !t->levels[region]);
    if (raze || (flags & 2)) {
        int16_t sack = w2c_citySackValue(t, city);
        int permitted = !late || (w2c_dice(t->computer->random, 1, 2, -1) && sack >= 900) || free_to_loot;
        pillage = permitted && !w2c_sackCity(t, city, side, sack, 1);
    }
    if (pillage) {
        int16_t value = w2c_cityPillageValue(t, city);
        if (!late || (w2c_dice(t->computer->random, 1, 2, -1) && value > 299) || free_to_loot)
            w2c_pillageCity(t, city, side, value, 1);
    }
    return raze ? W2C_ASSAULT_RETAINED : W2C_ASSAULT_OCCUPIED;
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
    int region = t->world_map->region[city];
    int free_to_loot = t->computer->personality[side] != 2 || (region < 8 && !t->levels[region]);
    int sack = !late || (w2c_dice(t->computer->random, 1, 2, -1) && value >= 900) || free_to_loot;
    if (sack) {
        if (value) {
            w2c_sackCity(t, city, side, value, 1);
        } else {
            int16_t pillage = w2c_cityPillageValue(t, city);
            int pillage_allowed = !late || (w2c_dice(t->computer->random, 1, 2, -1) && pillage > 299) || free_to_loot;
            if (pillage_allowed)
                w2c_pillageCity(t, city, side, pillage, 1);
        }
    }
    return 0;
}
