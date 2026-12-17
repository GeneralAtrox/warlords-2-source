#include "lane9c_hero_assault.h"

#ifdef W2C_COMPARE
#include "image_bridge.h"
#include "sites.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* A far army pointer in a block: offset word (2e1d:0x8880 + 22 * index), then segment word 0x1e1d. */
static void putArmyPointer(uint8_t *slot, uint16_t index)
{
    put16(slot, 0, (uint16_t)(index * W2C_BRIDGE_ARMY + 0x8880));
    put16(slot, 2, 0x1e1d);
}

int16_t w2c_sendComputerHeroAssaultBlock(int16_t slot, const uint8_t *targets, const uint8_t *side,
                                         const uint8_t *types, uint8_t *armies, const uint8_t *cities,
                                         const uint8_t *items, const uint8_t *sites, uint8_t *state,
                                         const uint8_t *armyCount, const uint8_t *levels, const uint8_t *units,
                                         uint8_t *modes, uint8_t *multiple, uint8_t *preview, const uint8_t *turn,
                                         const uint8_t *flag124, const uint8_t *ai)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    W2cBridge *b = g->b;
    W2cSelection *s = &b->selection;
    int hero = (int16_t)word16(targets, (uint16_t)(2 * slot));
    int city = (int16_t)word16(targets, (uint16_t)(0xc + 2 * slot));
    int target = (int16_t)word16(targets, 0x38);
    w2c_bridgeCitiesRawIn(b, 6, cities);
    w2c_bridgeSitesRawIn(b, 6, sites);
    for (int i = 0; i < 6; ++i) {
        b->items[i].x = w2c_bridgeWord(items, (unsigned)(29 * i));
        b->items[i].y = w2c_bridgeWord(items, (unsigned)(29 * i + 2));
    }
    b->rules.current_side = w2c_bridgeWord(side, 0);
    b->rules.hidden_map = w2c_bridgeWord(flag124, 0);
    b->turn.round = w2c_bridgeWord(turn, 0);
    w2c_bridgeArmiesIn(b, 8, armies);
    b->world.army_count = w2c_bridgeWord(armyCount, 0);
    b->world.strength = (const int8_t *)types;
    w2c_bridgeWords8(b->turn.levels, levels);
    w2c_bridgeTraitsIn(b, units);
    for (int i = 0; i < 8; ++i)
        w2c_bridgeAiPlayerIn(g, i, ai);
    s->leader = &b->armies[(uint16_t)(word16(state, 0x64) - 0x8880) / W2C_BRIDGE_ARMY];
    w2c_sendComputerHeroAssault(&b->turn, hero, city, target);
    w2c_bridgeArmiesOut(b, 8, armies);
    if (!s->armies[0])
        return 0;
    for (int i = 0; i < 8; ++i) {
        if (s->armies[i])
            putArmyPointer(state + 0x40 + 4 * i, (uint16_t)(s->armies[i] - b->armies));
        else
            put16(state, (uint16_t)(0x40 + 4 * i), 0), put16(state, (uint16_t)(0x42 + 4 * i), 0);
    }
    putArmyPointer(state + 0x64, (uint16_t)(s->leader - b->armies));
    if (b->turn.selected_hero)
        putArmyPointer(state + 0x60, (uint16_t)(b->turn.selected_hero - b->armies));
    else
        put16(state, 0x60, 0), put16(state, 0x62, 0);
    put16(state, 0, (uint16_t)b->world.group_count);
    put16(state, 2, (uint16_t)s->group_movement_points);
    put16(modes, 0, (uint16_t)s->bonus);
    put16(modes, 2, (uint16_t)s->status);
    put16(multiple, 0, (uint16_t)s->multiple);
    put16(preview, 0, (uint16_t)s->preview.count);
    put16(preview, 2, (uint16_t)s->preview.cursor);
    put16(preview, 4, (uint16_t)s->preview.affordable);
    return 0;
}
#endif
