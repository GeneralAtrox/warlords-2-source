#include "dlane12_c.h"

#include <string.h>

#include "computer_cities.h"
#include "computer_neutral.h"

enum { CITY_RECORDS = 0x157d, CITY_RECORD = 65, MAX_CITIES = 100 };

static W2DSavedCitySession session;
static W2DSavedPlayer player;
static W2DComputerPlan plans[8];
static W2DCity places[MAX_CITIES];

static int16_t word16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

/* The side (word 0x110) and, when asked, its city records (count word 0x157b, records from 0x157d: x +0, y +2,
   owner +21) used in place, so every write of the live function lands in the original's block. */
W2DSavedCitySession *w2d_l12_c_open(uint8_t *state, const uint8_t *plan, const uint8_t *attributes, int cities)
{
    int side = word16(state, 0x110);
    int count = cities ? word16(state, 0x157b) : 0;
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memset(plans, 0, sizeof plans);
    memset(places, 0, sizeof places);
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
    if (attributes)
        memcpy(player.attributes, attributes, sizeof player.attributes);
    player.plans = plans;
    player.state = state;
    session.player = &player;
    session.world.side = (int16_t)side;
    session.game.city_count = (int16_t)count;
    session.game.cities = cities ? (W2DCityRecord *)(state + CITY_RECORDS) : NULL;
    session.game.movement_cities = places;
    return &session;
}

void w2d_l12_c_close(uint8_t *plan)
{
    if (plan)
        memcpy(plan, plans[session.world.side].bytes, sizeof plans[0].bytes);
}

/* 2.2.4 6fc5:0b38: the distance (lordsDistance, 6e89:104f) from (x, y) to the nearest army not owned by the side
   (owner -1) or owned by `owner`, skipping neutral armies (owner 15) and, while the hidden-map word 0x124 is set,
   armies with no visible tile round them (isNearVisibleTile, 73a3:1920); 1000 when none. The army records are
   used in place: position +0, owner +5. */
int16_t w2d_nearestPlayerArmyDistanceBlocks(uint8_t *state, uint8_t *armies, const uint8_t *roads, int16_t x,
                                            int16_t y, int16_t owner)
{
    W2DSavedCitySession *s = w2d_l12_c_open(state, NULL, NULL, 0);
    int16_t count = word16(state, 0x181);
    W2DPoint from = {x, y};
    s->map.armies = (W2DArmy *)armies;
    s->map.army_count = count < 0 ? 0 : count;
    player.roads = (uint8_t *)roads;
    return w2d_nearestPlayerArmyDistance(s, from, owner);
}

/* 2.2.4 7582:01d2: rates the side's cities for the assault groups' special production (plan words 0x3a-0x40, flag
   bits 0x08/0x40/0x80 of plan byte 0x11e + city, each active group's speed word +0x58 and flag word +0x5a). The
   original takes no argument and never changes posture 7 here, which is the live function with an active assault
   (active_assault set); bestCityProductionType (73a3:1ca7, 73a3:123b) reads the advantage word 0xf0 + 2 * side. */
void w2d_rateComputerProductionBlocks(uint8_t *state, uint8_t *plan, const uint8_t *attributes)
{
    W2DSavedCitySession *s = w2d_l12_c_open(state, plan, attributes, 1);
    w2d_rateComputerProduction(s, 1);
    w2d_l12_c_close(plan);
}
