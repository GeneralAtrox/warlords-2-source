#include "city_conquest.h"
#include "quests.h"

static int16_t pillage_value(const W2cTurn *t, int type)
{
    uint8_t row[W2C_TYPE_BYTES];
    w2c_armytypeLookup(t->computer->unit_records, type, row);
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

static void w2c_makeCityRuins(W2cTurn *t, int city)
{
    W2cCity *c = &t->computer->combat->cities[city];
    uint16_t art = (uint16_t)(0xa0 + 2 * c->owner);
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) {
            unsigned index = (unsigned)(c->position.y + y) * W2C_MAP_WIDTH + c->position.x + x;
            t->world->tiles[index] = (t->world->tiles[index] & 0xff00) | (art + 16 * y + x);
        }
    c->owner = t->world_map->region[city] = 15;
    t->production[city].vectoring = 0;
    for (int i = 0; i < t->world->selection->movement->search->city_count; ++i) {
        W2cCityProduction *q = &t->production[i];
        if (q->vectoring && q->vector_target.x == c->position.x && q->vector_target.y == c->position.y) {
            q->current = -1;
            q->vectoring = q->remaining = q->vector_target.x = q->vector_target.y = 0;
        }
    }
}

static void pay_loot(W2cTurn *t, int side, int16_t gold)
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

static int w2c_pillageCity(W2cTurn *t, int city, int side, int16_t gold)
{
    if (!gold)
        return 0;
    pay_loot(t, side, gold);
    W2cCityProduction *q = &t->production[city];
    q->units[w2c_cityProductionCount(q) - 1] = -1;
    t->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
    change_diplomacy(t, side, 5, 0);
    return 1;
}

static int w2c_sackCity(W2cTurn *t, int city, int side, int16_t gold)
{
    if (!gold)
        return 0;
    W2cCityProduction *q = &t->production[city];
    int count = w2c_cityProductionCount(q);
    for (int i = 1; i < count; ++i)
        q->units[i] = -1;
    t->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
    pay_loot(t, side, gold);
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
    if ((decision == W2C_PILLAGE && !w2c_pillageCity(t, city, side, gold)) ||
        (decision == W2C_SACK && !w2c_sackCity(t, city, side, gold)) ||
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
