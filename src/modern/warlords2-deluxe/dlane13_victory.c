#include "dlane13_victory.h"

#include <string.h>

enum { GOLD = 0x185, GOLD_SIZE = 20, PENALTIES = 0x10e3, RAZING = 0x114, UNIT_SIZE = 62, UNIT_COST = 30 };

W2DVictory *w2d_l13_victory(L13Victory *c, uint8_t *state, const uint8_t *records, const uint8_t *flags)
{
    memset(c, 0, sizeof *c);
    c->state = state;
    c->game.cities = (W2DCityRecord *)(state + L13_CITIES);
    c->game.city_count = l13_rd16(state, L13_CITY_COUNT);
    c->game.movement_cities = c->movement;
    for (int i = 0; i < L13_CITY_LIMIT; ++i) {
        const uint8_t *city = c->game.cities[i].bytes;
        c->movement[i].position.x = l13_rd16(city, 0);
        c->movement[i].position.y = l13_rd16(city, 2);
        c->movement[i].owner = (int8_t)city[21];
    }
    for (uint32_t i = 0; i < 8; ++i) {
        c->levels[i] = l13_rd16(state, L13_LEVELS + 2 * i);
        c->game.gold[i] = l13_rd16(state, GOLD + GOLD_SIZE * i);
        c->v.penalties[i] = l13_rd16(state, PENALTIES + 2 * i);
    }
    for (uint32_t i = 0; records && i < 29; ++i) {
        int16_t id = l13_rd16(records, UNIT_SIZE * i);
        if (id >= 0 && id < 29)
            c->costs[id] = l13_rd16(records, UNIT_SIZE * i + UNIT_COST);
    }
    c->v.game = &c->game;
    c->v.map = &c->map;
    c->v.unit_costs = c->costs;
    c->v.player_levels = c->levels;
    c->v.side = l13_rd16(state, L13_SIDE);
    c->v.razing_allowed = l13_rd16(state, RAZING);
    c->v.show_ui = flags ? flags[0] : 0;
    c->v.network = flags ? flags[1] : 0;
    c->v.context = c;
    return &c->v;
}

void w2d_l13_victoryBack(const L13Victory *c)
{
    for (uint32_t i = 0; i < 8; ++i) {
        l13_wr16(c->state, GOLD + GOLD_SIZE * i, c->game.gold[i]);
        l13_wr16(c->state, PENALTIES + 2 * i, c->v.penalties[i]);
    }
}

/* The loss record at ds:0x8db8: gold[3], total, remaining, count, types[3]. The live slot loops read and raise the
   count they have just cleared, so only the entries they fill change. */
static void read_loss(W2DProductionLoss *loss, const uint8_t *block)
{
    for (uint32_t i = 0; i < 3; ++i) {
        loss->gold[i] = l13_rd16(block, 2 * i);
        loss->types[i] = l13_rd16(block, 12 + 2 * i);
    }
    loss->total = l13_rd16(block, 6);
    loss->remaining = l13_rd16(block, 8);
    loss->count = l13_rd16(block, 10);
}

static void write_loss(uint8_t *block, const W2DProductionLoss *loss)
{
    for (uint32_t i = 0; i < 3; ++i) {
        l13_wr16(block, 2 * i, loss->gold[i]);
        l13_wr16(block, 12 + 2 * i, loss->types[i]);
    }
    l13_wr16(block, 6, loss->total);
    l13_wr16(block, 8, loss->remaining);
    l13_wr16(block, 10, loss->count);
}

/* 2.2.4 9c78:03d9 */
int16_t w2d_findSackAmountBlocks(int16_t city, uint8_t *state, const uint8_t *records)
{
    static L13Victory c;
    return w2d_findSackAmount(w2d_l13_victory(&c, state, records, NULL), city);
}

/* 2.2.4 9c78:0442 */
int16_t w2d_findPillageAmountBlocks(int16_t city, uint8_t *state, const uint8_t *records)
{
    static L13Victory c;
    return w2d_findPillageAmount(w2d_l13_victory(&c, state, records, NULL), city);
}

/* 2.2.4 9c78:049e */
void w2d_pillageProductionBlocks(int16_t city, uint8_t *state, const uint8_t *records, uint8_t *loss)
{
    static L13Victory c;
    W2DVictory *v = w2d_l13_victory(&c, state, records, NULL);
    read_loss(&v->loss, loss);
    w2d_pillageProduction(v, city);
    write_loss(loss, &v->loss);
}

/* 2.2.4 9c78:0559 */
void w2d_sackProductionBlocks(int16_t city, uint8_t *state, const uint8_t *records, uint8_t *loss)
{
    static L13Victory c;
    W2DVictory *v = w2d_l13_victory(&c, state, records, NULL);
    read_loss(&v->loss, loss);
    w2d_sackProduction(v, city);
    write_loss(loss, &v->loss);
}

static void show(void *context, W2DVictoryEvent kind, int16_t a, int16_t b)
{
    L13Victory *c = context;
    switch (kind) {
    case W2D_VICTORY_NOTICE:
        W2D_CALL(w2d_l13_cityNotice)(c->side, a, b);
        if (b == 1) /* The original asks whether the razed city shows right after the notice. */
            c->v.raze_visible = W2D_CALL(w2d_l13_squareVisible)(c->movement[a].position.x, c->movement[a].position.y);
        break;
    case W2D_VICTORY_RAZE_DRAW:
        W2D_CALL(w2d_l13_drawSquare)(a, b, 0);
        break;
    case W2D_VICTORY_NEWS:
        W2D_CALL(w2d_l13_news)(a, 0, b, 0, 0);
        break;
    case W2D_VICTORY_PRODUCTION_LOSSES:
        W2D_CALL(w2d_l13_productionLosses)(a);
        break;
    case W2D_VICTORY_TREASURY:
        W2D_CALL(w2d_l13_treasury)();
        break;
    default: /* No other event comes from the three receivers; the tracer would miss a call. */
        break;
    }
}

/* 2.2.4 9c78:08b8 */
void w2d_msgSackBlocks(int16_t side, int16_t city, int16_t penalty, uint8_t *state, const uint8_t *records,
                       uint8_t *loss, const uint8_t *flags)
{
    static L13Victory c;
    W2DVictory *v = w2d_l13_victory(&c, state, records, flags);
    c.side = side;
    v->event = show;
    read_loss(&v->loss, loss);
    w2d_msgSack(v, side, city, penalty);
    write_loss(loss, &v->loss);
    w2d_l13_victoryBack(&c);
}

/* 2.2.4 9c78:0974 */
void w2d_msgPillageBlocks(int16_t side, int16_t city, int16_t penalty, uint8_t *state, const uint8_t *records,
                          uint8_t *loss, const uint8_t *flags)
{
    static L13Victory c;
    W2DVictory *v = w2d_l13_victory(&c, state, records, flags);
    c.side = side;
    v->event = show;
    read_loss(&v->loss, loss);
    w2d_msgPillage(v, side, city, penalty);
    write_loss(loss, &v->loss);
    w2d_l13_victoryBack(&c);
}

/* 2.2.4 9c78:0a30 */
void w2d_msgRazeBlocks(int16_t side, int16_t city, int16_t penalty, uint8_t *state, uint8_t *tiles,
                       const uint8_t *flags)
{
    static L13Victory c;
    W2DVictory *v = w2d_l13_victory(&c, state, NULL, flags);
    c.side = side;
    c.map.tiles = tiles;
    v->event = show;
    w2d_msgRaze(v, side, city, penalty);
    w2d_l13_victoryBack(&c);
}
