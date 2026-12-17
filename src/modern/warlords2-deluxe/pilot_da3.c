#include "pilot_da3.h"

#include <string.h>

#include "computer_assault.h"
#include "computer_neutral.h"
#include "deluxe.h"
#include "saved_player.h"

enum { PLAN = sizeof(((W2DComputerPlan *)0)->bytes), SLOT = 0x5c, FIRST_SLOT = 0x24c };

extern int rank_recruitment_city(const W2DSavedCitySession *s, int fallback, uint32_t *seed);
extern void measure_assault_routes(const W2DSavedCitySession *s, int start, int distance[100]);
extern int count_rival_neighbors(const W2DSavedCitySession *s, int city, int rival);

static uint16_t word16(const uint8_t *block, uint32_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void put_word16(uint8_t *block, uint32_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

static W2DSavedCitySession session;
static W2DSavedPlayer player;
static W2DComputerPlan plans[8];

/* The session the rebuilt functions read: the side (byte 0x110), its city records, its plan and the route table. */
static int open_session(const uint8_t *state, const uint8_t *plan, const uint8_t *routes)
{
    int side = state[0x110];
    int16_t count = (int16_t)word16(state, 0x157b);
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memset(plans, 0, sizeof plans);
    if (side > 7)
        side = 0;
    if (plan)
        memcpy(plans[side].bytes, plan, PLAN);
    if (routes)
        memcpy(player.city_routes, routes, sizeof player.city_routes);
    player.plans = plans;
    player.state = (uint8_t *)state;
    session.player = &player;
    session.world.side = (int16_t)side;
    session.game.city_count = count > 100 ? 100 : count;
    session.game.cities = (W2DCityRecord *)(state + 0x157d);
    return side;
}

/* 2.2.4 654d:09cb (2.2.6 6576:09cb): scores the side's cities by their plan posture (plan byte 0x56 + city: 7, 2 or
   3) with a dice roll (1a59:0684, the generator state seed) and returns the best, or the fallback. */
int16_t w2d_rankRecruitmentCityBlocks(const uint8_t *state, const uint8_t *plan, uint8_t *seed, int16_t fallback)
{
    uint32_t generator = (uint32_t)word16(seed, 0) | (uint32_t)word16(seed, 2) << 16;
    open_session(state, plan, NULL);
    int16_t city = (int16_t)rank_recruitment_city(&session, fallback, &generator);
    put_word16(seed, 0, (uint16_t)generator);
    put_word16(seed, 2, (uint16_t)(generator >> 16));
    return city;
}

/* 2.2.4 6634:0622 (2.2.6 665d:0622): scratch (the block ds:0x7f9a points at) holds three 100-word arrays: reached
   (+0), cost (+200) and visited (+400) per city. The rebuilt function returns the distances, 10000 where no route
   reached, so the arrays are made from them: reached and visited where a distance exists, the cost zero otherwise. */
void w2d_measureAssaultRoutesBlocks(const uint8_t *state, uint8_t *scratch, const uint8_t *routes, int16_t start)
{
    int distance[100];
    open_session(state, NULL, routes);
    int count = session.game.city_count;
    measure_assault_routes(&session, start, distance);
    for (int i = 0; i < count; ++i) {
        int reached = distance[i] != 10000;
        put_word16(scratch, 2u * (uint32_t)i, (uint16_t)reached);
        put_word16(scratch, 200u + 2u * (uint32_t)i, reached ? (uint16_t)distance[i] : 0);
        put_word16(scratch, 400u + 2u * (uint32_t)i, (uint16_t)reached);
    }
}

/* 2.2.4 6634:0aff (2.2.6 665d:0aff): for assault slot `slot` of the plan (records of 0x5c bytes from 0x24c: rival at
   +2, six target cities from +0xe), counts each target's neighbours held by the rival and stores them at +0x32. */
void w2d_countRivalNeighborsBlocks(const uint8_t *state, uint8_t *plan, const uint8_t *routes, int16_t slot)
{
    int side = open_session(state, plan, routes);
    uint8_t *record = plans[side].bytes + FIRST_SLOT + SLOT * (uint32_t)slot;
    int rival = (int16_t)word16(record, 2);
    for (int i = 0; i < 6; ++i) {
        int target = (int16_t)word16(record, 0x0e + 2u * (uint32_t)i);
        if (target != -1)
            put_word16(record, 0x32 + 2u * (uint32_t)i, (uint16_t)count_rival_neighbors(&session, target, rival));
    }
    memcpy(plan, plans[side].bytes, PLAN);
}

/* 2.2.4 71cd:047f (2.2.6 71f6:047f): refreshes assault slot `slot`'s target list as above and returns the count. */
int16_t w2d_refreshAssaultTargetsBlocks(const uint8_t *state, uint8_t *plan, const uint8_t *routes, int16_t slot)
{
    int side = open_session(state, plan, routes);
    int16_t count = (int16_t)w2d_refreshAssaultTargets(&session, plans[side].bytes + FIRST_SLOT + SLOT * (uint32_t)slot);
    memcpy(plan, plans[side].bytes, PLAN);
    return count;
}
