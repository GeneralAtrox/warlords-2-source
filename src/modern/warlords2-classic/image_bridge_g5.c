/* Comparison library only: see image_bridge_g5.h. */
#include "image_bridge_g5.h"
#include <string.h>

W2cG5 *w2c_g5Reset(void)
{
    static W2cG5 g;
    memset(&g, 0, sizeof(g));
    g.b = w2c_bridgeReset();
    g.b->turn.world_map = &g.nw;
    g.b->turn.computer = &g.ai;
    g.ai.random = &g.random;
    g.ai.unit_grades = g.grades;
    g.ai.unit_records = g.b->traits;
    g.ai.city_defence = g.b->defence;
    return &g;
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
    g->b->rules.city_count = count;
    g->records = n;
    memcpy(g->nw.region, g->b->region, sizeof(g->nw.region));
}

void w2c_g5CitiesOut(W2cG5 *g, uint8_t *table)
{
    memcpy(g->b->region, g->nw.region, sizeof(g->nw.region));
    w2c_bridgeCitiesOut(g->b, table);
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
