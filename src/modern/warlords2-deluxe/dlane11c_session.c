#include "dlane11c.h"

#include <string.h>

#include "computer_assault.h"

enum { CITY_RECORDS = 0x157d, CITY_RECORD = 65, MAX_CITIES = 100 };

static W2DSavedCitySession session;
static W2DSavedPlayer player;
static W2DComputerPlan plans[8];
static W2DCity places[MAX_CITIES];

static int16_t word16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

W2DSavedPlayer *w2d_l11c_player(void)
{
    return &player;
}

/* The side (word 0x110), its city records (count word 0x157b, records from 0x157d: x +0, y +2, owner +21), gold
   (word 0x185, 20 bytes a side), the diplomacy rows (0x153b, eight bytes a side), the game turn (91a2:2f0b reads
   word 0x135, at least 1) and the side's plan. The records are used in place, so every write of the live function
   lands in the original's block. */
W2DSavedCitySession *w2d_l11c_open(uint8_t *state, const uint8_t *plan)
{
    int side = word16(state, 0x110);
    int count = word16(state, 0x157b);
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memset(plans, 0, sizeof plans);
    if (side < 0 || side > 7)
        side = 0;
    if (count < 0)
        count = 0;
    if (count > MAX_CITIES)
        count = MAX_CITIES;
    for (int i = 0; i < count; ++i) {
        const uint8_t *record = state + CITY_RECORDS + CITY_RECORD * i;
        places[i].position.x = word16(record, 0);
        places[i].position.y = word16(record, 2);
        places[i].owner = (int8_t)record[21];
    }
    if (plan)
        memcpy(plans[side].bytes, plan, sizeof plans[side].bytes);
    player.plans = plans;
    player.state = state;
    player.orders.relations = state + 0x153b;
    session.player = &player;
    session.world.side = (int16_t)side;
    session.game.city_count = (int16_t)count;
    session.game.cities = (W2DCityRecord *)(state + CITY_RECORDS);
    session.game.movement_cities = places;
    for (int i = 0; i < 8; ++i)
        session.game.gold[i] = word16(state, 0x185 + 20u * (uint32_t)i);
    session.turn = word16(state, 0x135) > 1 ? word16(state, 0x135) : 1;
    return &session;
}

void w2d_l11c_routes(const uint8_t *routes, const uint8_t *seed)
{
    if (routes)
        memcpy(player.city_routes, routes, sizeof player.city_routes);
    if (seed)
        player.seed = (uint32_t)(uint16_t)word16(seed, 0) | (uint32_t)(uint16_t)word16(seed, 2) << 16;
}

void w2d_l11c_close(uint8_t *plan, uint8_t *seed)
{
    if (plan)
        memcpy(plan, plans[session.world.side].bytes, sizeof plans[0].bytes);
    if (seed)
        for (int i = 0; i < 4; ++i)
            seed[i] = (uint8_t)(player.seed >> 8 * i);
}

/* 2.2.4 6634:0c34: frees the side's posture-6 cities (posture 8, the city's word +49 cleared and the city sent with
   1762:17d9, a no-op while the network byte ds:0x34cc is clear: production.send stays NULL), then re-picks each
   active assault slot's four source cities (select_assault_sources, 6634:0cd8). */
void w2d_assignAssaultProductionBlocks(uint8_t *state, uint8_t *plan, const uint8_t *attributes)
{
    W2DSavedCitySession *s = w2d_l11c_open(state, plan);
    memcpy(player.attributes, attributes, sizeof player.attributes);
    w2d_assignAssaultProduction(s);
    w2d_l11c_close(plan, NULL);
}

/* 2.2.4 654d:0907: for each active assault slot whose rally city (+4) the side holds, marks the rally posture 7 and
   points each posture-6 source city (+6, four words) at the rally (73a3:1103 writes words +49, +51, +53). */
void w2d_restoreAssaultRallyBlocks(uint8_t *state, uint8_t *plan)
{
    W2DSavedCitySession *s = w2d_l11c_open(state, plan);
    w2d_restoreAssaultRally(s);
    w2d_l11c_close(plan, NULL);
}

/* 2.2.4 6634:0f8e (argument 0): the rival side the new assault goes after, from dice, city counts, the plan's
   battle history words (+0x3bc..+0x40c), temperament, ratings (word 0x10e3 a side), capitals (0x193, 20 bytes a
   side) and the diplomacy rows. */
int16_t w2d_rankAssaultRivalsBlocks(uint8_t *state, uint8_t *plan, const uint8_t *routes, uint8_t *seed)
{
    W2DSavedCitySession *s = w2d_l11c_open(state, plan);
    w2d_l11c_routes(routes, seed);
    int16_t rival = (int16_t)rank_assault_rivals(s);
    w2d_l11c_close(plan, seed);
    return rival;
}

/* 2.2.4 6634:0000: opens a new assault slot against the ranked rival when rally cities allow it. */
void w2d_considerNewAssaultBlocks(uint8_t *state, uint8_t *plan, const uint8_t *routes, const uint8_t *attributes,
                                  uint8_t *seed)
{
    W2DSavedCitySession *s = w2d_l11c_open(state, plan);
    w2d_l11c_routes(routes, seed);
    memcpy(player.attributes, attributes, sizeof player.attributes);
    w2d_considerNewAssault(s);
    w2d_l11c_close(plan, seed);
}
