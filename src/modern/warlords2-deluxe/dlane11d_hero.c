#include "dlane11d.h"

#include <stdio.h>
#include <string.h>

#include "combat.h"
#include "computer_hero.h"
#include "pilot_da.h"
#include "saved_player.h"

enum {
    STATE_SIDE = 0x110, STATE_TURN = 0x135, STATE_ARMIES = 0x181, STATE_CAPITALS = 0x193, STATE_RUINS = 0x811,
    STATE_CLASSES = 0x710, STATE_CITY_COUNT = 0x157b, STATE_CITIES = 0x157d, CITY_RECORD = 65, RUIN_RECORD = 31,
    MAX_CITIES = 9, MAX_RUINS = 40, MAX_ARMIES = 8, ARMY_BANK = 0x8880, PLAN_BYTES = 0x200
};

static W2DSavedCitySession session;
static W2DSavedPlayer player;
static W2DComputerPlan plans[8];
static W2DCity places[1 + MAX_CITIES];
static W2DRuin ruins[MAX_RUINS];

static int16_t rw(const uint8_t *block)
{
    return (int16_t)(block[0] | block[1] << 8);
}

static void ww(uint8_t *block, int16_t value)
{
    block[0] = (uint8_t)value;
    block[1] = (uint8_t)((uint16_t)value >> 8);
}

static int clamp(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

/* The session the live functions read, over the original's blocks. places[0] is city record -1 (0x157d - 65), the
   record the original reads when no city lies under the capital. */
static W2DSavedCitySession *open_session(uint8_t *state, uint8_t *tiles, const uint8_t *plan)
{
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memset(plans, 0, sizeof plans);
    int side = clamp(rw(state + STATE_SIDE), 0, 7);
    int cities = clamp(rw(state + STATE_CITY_COUNT), 0, MAX_CITIES);
    for (int i = -1; i < cities; ++i) {
        const uint8_t *record = state + STATE_CITIES + CITY_RECORD * i;
        places[i + 1].position.x = rw(record);
        places[i + 1].position.y = rw(record + 2);
        places[i + 1].owner = (int8_t)record[21];
    }
    for (int i = 0; i < MAX_RUINS; ++i) {
        const uint8_t *record = state + STATE_RUINS + RUIN_RECORD * i;
        ruins[i].position.x = rw(record);
        ruins[i].position.y = rw(record + 2);
        ruins[i].kind = (int8_t)record[24];
    }
    if (plan)
        memcpy(plans[side].bytes, plan, PLAN_BYTES);
    player.state = state;
    player.plans = plans;
    player.finder.table.tile_classes = (const int8_t *)(state + STATE_CLASSES);
    session.player = &player;
    session.world.side = rw(state + STATE_SIDE);
    session.turn = rw(state + STATE_TURN);
    session.game.cities = (W2DCityRecord *)(state + STATE_CITIES);
    session.game.movement_cities = places + 1;
    session.game.city_count = (int16_t)cities;
    session.map.tiles = tiles;
    session.map.armies = (W2DArmy *)(tiles + ARMY_BANK);
    session.map.army_count = (int16_t)clamp(rw(state + STATE_ARMIES), 0, MAX_ARMIES);
    session.map.ruins = ruins;
    session.map.ruin_count = (int16_t)clamp(rw(state + 0x80f), 0, MAX_RUINS);
    session.map.finder = &player.finder;
    return &session;
}

/* 2.2.4 6c6e:11ce (slot, far heroes): the 64-byte hero target list, the plan the far pointer ds:0xb22 points at (garrison
   byte 0x182 + the slot's city), the dice from the rand state. The original then formats its "Hero choice" trace into
   ds:0x99ee for an empty logger (a7c3:00bf); the adapter writes the same text there. */
int16_t w2d_chooseComputerHeroObjectiveBlocks(int16_t slot, uint8_t *heroes, const uint8_t *plan, uint8_t *seed,
                                              uint8_t *message)
{
    W2DComputerHeroes h;
    memcpy(&h, heroes, sizeof h); /* 32 little-endian words, the original's layout */
    uint32_t generator = (uint32_t)(uint16_t)rw(seed) | (uint32_t)(uint16_t)rw(seed + 2) << 16;
    int city = h.city[slot];
    int garrison = city < 0 ? 0 : plan[0x182 + city];
    int16_t choice = w2d_chooseComputerHeroObjective(&h, slot, garrison, &generator);
    ww(seed, (int16_t)generator);
    ww(seed + 2, (int16_t)(generator >> 16));
    char text[64];
    int n = snprintf(text, sizeof text, "Hero choice [Q %d S %d E %d I %d ] %d", h.quest, h.site, h.enemy_city,
                     h.item, choice);
    memcpy(message, text, (size_t)n + 1);
    return choice;
}

/* 2.2.4 6c6e:1ba2 (site, hero): ruin record `site`, the hero's army record, the turn (word 0x135, at least 1), the plan
   word 0x48 (far pointer ds:0xb22), the road map (isNearVisibleTile's segment) and the tile flags. */
int w2d_isComputerHeroSiteEligibleBlocks(uint8_t *state, uint8_t *tiles, const uint8_t *roads,
                                         const uint8_t *plan, int16_t site, int16_t hero)
{
    W2DSavedCitySession *s = open_session(state, tiles, plan);
    player.roads = (uint8_t *)roads;
    return w2d_isComputerHeroSiteEligible(s, site, hero);
}

/* 2.2.4 692e:0bfb (no arguments): the home city is the one under the side's capital (words 0x193 + 20 * side), as the
   original finds it with getCityAt; the claimed city's owner byte 0x2f is written in the state, then sent to network
   players (1762:17d9, idle with the network byte off). */
void w2d_claimUnassignedCityRegionBlocks(uint8_t *state, uint8_t *tiles)
{
    W2DSavedCitySession *s = open_session(state, tiles, NULL);
    const uint8_t *capital = state + STATE_CAPITALS + 20 * clamp(s->world.side, 0, 7);
    int16_t home = w2d_getCityAt(s->game.movement_cities, s->game.city_count, rw(capital), rw(capital + 2));
    w2d_claimUnassignedCityRegion(s, home);
}

/* 2.2.4 6c6e:046c (x, y): the hero is the selected army, the far pointer ds:0x8048 into the army records (army_segment
   is the tile segment's value); the item records' holder and status are written in the state, each one sent to
   network players (1762:1877, idle with the network byte off). */
void w2d_collectDroppedHeroItemsBlocks(uint8_t *state, uint8_t *tiles, const uint8_t *selected,
                                       uint16_t army_segment, int16_t x, int16_t y)
{
    W2DSavedCitySession *s = open_session(state, tiles, NULL);
    int16_t hero = w2d_armyIndexFromFar(state, (uint16_t)rw(selected), (uint16_t)rw(selected + 2), army_segment);
    W2DPoint point;
    point.x = x;
    point.y = y;
    w2d_collectDroppedHeroItems(s, hero, point);
}
