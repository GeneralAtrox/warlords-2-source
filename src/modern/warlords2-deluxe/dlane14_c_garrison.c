#include "dlane14_c.h"

#include <string.h>

#include "production.h"

enum {
    NEUTRALS = 0x11a, SIDE = 0x110, STRENGTH_BONUS = 0xf0, CAMERA = 0x175, ARMY_COUNT = 0x181, CLASSES = 0x710,
    CITY_COUNT = 0x157b, CITIES = 0x157d, CITY_SIZE = 65, ARMY_LIMIT = 1000, ARMY_BYTES = 22
};
enum { CITY_OWNER = 21, CITY_BUILD = 44, CITY_LEFT = 45, CITY_PRODUCES = 48, NEUTRAL = 15, CITY_CLASS = 10 };
enum { ACTIVE_NEUTRALS = 2, NEUTRAL_POSTURE = 2, FULL_GARRISON = 4 };

typedef char army_record_size[sizeof(W2DArmy) == ARMY_BYTES ? 1 : -1];

/* 2.2.4 82d9:033d, W3 prod.cpp doNeutralProduction. With active neutrals, each standing neutral city that produces
   counts its timer down and recruits when it runs out; unless production is under way, a city with fewer than four
   armies standing on it orders new production. */
void w2d_doNeutralProduction(uint8_t *state, const uint8_t *tiles, uint8_t *count)
{
    if (l14c_rd16(state, NEUTRALS) < ACTIVE_NEUTRALS)
        return;
    for (int16_t i = l14c_rd16(state, CITY_COUNT); i-- > 0;) {
        uint8_t *city = state + CITIES + CITY_SIZE * i;
        if (city[CITY_OWNER] != NEUTRAL)
            continue;
        const int16_t x = l14c_rd16(city, 0), y = l14c_rd16(city, 2);
        if (state[CLASSES + tiles[(uint16_t)(224 * y + 2 * x)]] != CITY_CLASS || !city[CITY_PRODUCES])
            continue;
        if (city[CITY_LEFT] && --city[CITY_LEFT] == 0)
            W2D_CALL(w2d_l14_cRecruit)(i);
        if (W2D_CALL(w2d_l14_cUnderway)(i))
            continue;
        W2D_CALL(w2d_l14_cCollectArmies)(x, y, count);
        if (l14c_rd16(count, 0) < FULL_GARRISON)
            W2D_CALL(w2d_l14_cStartProduction)(i, NEUTRAL_POSTURE, -1, 0);
    }
}

static void draw_square(void *context, W2DPoint at)
{
    (void)context;
    W2D_CALL(w2d_l14_cDrawSquare)(at.x, at.y, 0);
}

/* 2.2.4 82d9:0469. The original recruits the city's production at the city at once: no destination, the owner's
   strength bonus, installed locally through 76ab:0338 with no order sent, then the building type and timer are
   reset. The live function is w2d_recruitCityArmy as scenario_garrison.c's garrisons() calls it. */
void w2d_produceCityArmyBlocks(int16_t city, uint8_t *state, uint8_t *tiles, uint8_t *armies, uint8_t *scratch,
                               const uint8_t *view, const uint8_t *windows)
{
    static W2DProduction p;
    static W2DVictory world;
    static W2DAssaultState game;
    static W2DArmyMap map;
    memset(&p, 0, sizeof p);
    memset(&world, 0, sizeof world);
    memset(&game, 0, sizeof game);
    memset(&map, 0, sizeof map);
    game.cities = (W2DCityRecord *)(state + CITIES);
    game.city_count = l14c_rd16(state, CITY_COUNT);
    for (uint32_t i = 0; i < 4; ++i)
        game.camera[i] = l14c_rd16(state, CAMERA + 2 * i);
    map.armies = (W2DArmy *)armies;
    map.tiles = tiles;
    map.army_count = l14c_rd16(state, ARMY_COUNT);
    world.game = &game;
    world.map = &map;
    world.side = l14c_rd16(state, SIDE);
    world.panel.open_windows = l14c_rd16(windows, 0);
    p.world = &world;
    p.capacity = ARMY_LIMIT;
    p.current_view = l14c_rd16(view, 0);
    p.draw_square = draw_square;
    uint8_t *record = state + CITIES + CITY_SIZE * city;
    const int8_t owner = (int8_t)record[CITY_OWNER];
    p.strength_bonus = owner == NEUTRAL ? 0 : l14c_rd16(state, STRENGTH_BONUS + 2 * owner);
    memcpy(&p.scratch, scratch, ARMY_BYTES);
    const W2DPoint at = { l14c_rd16(record, 0), l14c_rd16(record, 2) };
    const int16_t index = w2d_recruitCityArmy(&p, city, at, -1);
    if (index >= 0) {
        memcpy(scratch, &map.armies[index], ARMY_BYTES);
        record[CITY_BUILD] = 255;
        record[CITY_LEFT] = 0;
    }
    l14c_wr16(state, ARMY_COUNT, map.army_count);
}
