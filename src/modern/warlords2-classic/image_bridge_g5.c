/* Comparison library only: see image_bridge_g5.h. */
#include "image_bridge_g5.h"
#include <string.h>

static W2cG5 the_g5;

W2cG5 *w2c_g5Self(void)
{
    return &the_g5;
}

W2cG5 *w2c_g5Reset(void)
{
    memset(&the_g5, 0, sizeof(the_g5));
    the_g5.b = w2c_bridgeReset();
    the_g5.b->turn.world_map = &the_g5.nw;
    the_g5.b->turn.computer = &the_g5.ai;
    the_g5.ai.random = &the_g5.random;
    the_g5.ai.unit_grades = the_g5.grades;
    the_g5.ai.unit_records = the_g5.b->traits;
    the_g5.ai.city_defence = the_g5.b->defence;
    return &the_g5;
}

static void words_in(int16_t *out, const uint8_t *p, int count)
{
    for (int i = 0; i < count; ++i) out[i] = w2c_bridgeWord(p, 2u * (unsigned)i);
}

static void words_out(uint8_t *p, const int16_t *in, int count)
{
    for (int i = 0; i < count; ++i) w2c_bridgePut(p, 2u * (unsigned)i, in[i]);
}

void w2c_g5PlayerIn(W2cG5 *g, int side, const uint8_t *r)
{
    W2cAIPlayer *p = &g->ai.player[side];
    words_in(p->settings, r, 43);
    memcpy(p->role, r + 0x56, 100);
    memcpy(p->turns_held, r + 0xba, 100);
    memcpy(p->flags, r + 0x11e, 100);
    memcpy(p->garrison, r + 0x182, 100);
    memcpy(p->reserve, r + 0x1e6, 100);
    p->plan_count = w2c_bridgeWord(r, 0x24a);
    words_in((int16_t *)p->plans, r + 0x24c, 4 * 46);
    words_in(&p->opponent[0][0], r + 0x3bc, 56);
}

void w2c_g5PlayerOut(const W2cG5 *g, int side, uint8_t *r)
{
    const W2cAIPlayer *p = &g->ai.player[side];
    words_out(r, p->settings, 43);
    memcpy(r + 0x56, p->role, 100);
    memcpy(r + 0xba, p->turns_held, 100);
    memcpy(r + 0x11e, p->flags, 100);
    memcpy(r + 0x182, p->garrison, 100);
    memcpy(r + 0x1e6, p->reserve, 100);
    w2c_bridgePut(r, 0x24a, p->plan_count);
    words_out(r + 0x24c, (const int16_t *)p->plans, 4 * 46);
    words_out(r + 0x3bc, &p->opponent[0][0], 56);
}

void w2c_g5CitiesIn(W2cG5 *g, const uint8_t *table, int records)
{
    /* Records past the count word are still in the original's memory and a city number can point at them. */
    static uint8_t copy[2 + W2C_BRIDGE_CITY * W2C_GAME_CITIES];
    int16_t count = w2c_bridgeWord(table, 0);
    int n = records < 0 ? 0 : records > W2C_GAME_CITIES ? W2C_GAME_CITIES : records;
    memcpy(copy, table, 2u + (unsigned)W2C_BRIDGE_CITY * (unsigned)n);
    w2c_bridgePut(copy, 0, (int16_t)n);
    w2c_bridgeCitiesIn(g->b, copy);
    g->b->rules.city_count = (int16_t)(count < 0 ? 0 : count > n ? n : count);
    g->records = n;
    memcpy(g->nw.region, g->b->region, sizeof(g->nw.region));
}

void w2c_g5CitiesOut(W2cG5 *g, uint8_t *table)
{
    int16_t count = g->b->rules.city_count;
    memcpy(g->b->region, g->nw.region, sizeof(g->nw.region));
    g->b->rules.city_count = (int16_t)g->records;
    w2c_bridgeCitiesOut(g->b, table);
    g->b->rules.city_count = count;
}

void w2c_g5MapWords(W2cG5 *g, const uint8_t *map, int words)
{
    for (int i = 0; i < words; ++i) g->b->tiles[i] = (uint16_t)w2c_bridgeWord(map, 2u * (unsigned)i);
}

void w2c_g5ActiveIn(W2cG5 *g, const uint8_t *words16)
{
    words_in(g->b->turn.active, words16, 8);
    words_in(g->b->turn.order, words16 + 16, 8);
}

void w2c_g5LinksIn(W2cG5 *g, const uint8_t *links)
{
    int n = g->records;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < 6; ++j) {
            g->nw.neighbour[i][j] = links[i * 6 + j];
            g->nw.cost[i][j] = links[0x258 + i * 6 + j];
        }
}

void w2c_g5WordsIn(int16_t *out, const uint8_t *p, int count) { words_in(out, p, count); }

void w2c_g5WordsOut(uint8_t *p, const int16_t *in, int count) { words_out(p, in, count); }

void w2c_g5CityTiles(W2cG5 *g, const uint8_t *map)
{
    for (int i = 0; i < g->records; ++i) {
        W2cPoint p = g->b->cities[i].position;
        if (p.x < 0 || p.x >= W2C_MAP_WIDTH || p.y < 0 || p.y >= W2C_MAP_HEIGHT)
            continue;
        g->b->tiles[p.y * W2C_MAP_WIDTH + p.x] = (uint16_t)w2c_bridgeWord(map, 2u * (unsigned)(p.y * W2C_MAP_WIDTH + p.x));
    }
}

void w2c_g5CitiesRaw(W2cG5 *g, const uint8_t *records, int count)
{
    static uint8_t table[2 + W2C_BRIDGE_CITY * W2C_GAME_CITIES];
    int n = count < 0 ? 0 : count > W2C_GAME_CITIES ? W2C_GAME_CITIES : count;
    w2c_bridgePut(table, 0, (int16_t)n);
    memcpy(table + 2, records, (size_t)W2C_BRIDGE_CITY * (size_t)n);
    w2c_g5CitiesIn(g, table, n);
}

void w2c_g5CitiesRawOut(W2cG5 *g, uint8_t *records)
{
    static uint8_t table[2 + W2C_BRIDGE_CITY * W2C_GAME_CITIES];
    memcpy(table + 2, records, (size_t)W2C_BRIDGE_CITY * (size_t)g->records);
    w2c_g5CitiesOut(g, table);
    memcpy(records, table + 2, (size_t)W2C_BRIDGE_CITY * (size_t)g->records);
}

void w2c_g5GoldIn(W2cG5 *g, const uint8_t *sides, int count)
{
    for (int i = 0; i < count && i < 8; ++i) g->b->turn.gold[i] = w2c_bridgeWord(sides, (unsigned)(W2C_BRIDGE_SIDE * i));
}

void w2c_g5GoldOut(const W2cG5 *g, uint8_t *sides, int count)
{
    for (int i = 0; i < count && i < 8; ++i) w2c_bridgePut(sides, (unsigned)(W2C_BRIDGE_SIDE * i), g->b->turn.gold[i]);
}
