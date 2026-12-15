/* Comparison library only: see image_bridge_g3.h. */
#include "image_bridge_g3.h"
#include <string.h>

static const uint8_t *visibility_flags;

static int tile_visible(W2cSelection *selection, W2cPoint tile)
{
    (void)selection;
    return (visibility_flags[(unsigned)tile.y * W2C_MAP_WIDTH + (unsigned)tile.x] & 0x20) != 0;
}

void w2c_g3VisibilityIn(W2cBridge *b, const uint8_t *flags)
{
    visibility_flags = flags;
    b->rules.visibility = flags;
    b->selection.tile_visible = tile_visible;
}

enum { WIDE = W2C_GAME_CITIES + 5 };

static uint8_t window[2 + W2C_BRIDGE_CITY * W2C_GAME_CITIES];
static W2cCityProduction wide[WIDE];

static void window_in(W2cBridge *b, const uint8_t *records, int count)
{
    memset(window, 0, sizeof(window));
    w2c_bridgePut(window, 0, (int16_t)count);
    memcpy(window + 2, records, (size_t)count * W2C_BRIDGE_CITY);
    w2c_bridgeCitiesIn(b, window);
}

static void window_out(const W2cBridge *b, uint8_t *records, int count)
{
    w2c_bridgeCitiesOut(b, window);
    memcpy(records, window + 2, (size_t)count * W2C_BRIDGE_CITY);
}

void w2c_g3CitiesIn(W2cBridge *b, const uint8_t *records)
{
    window_in(b, records, W2C_GAME_CITIES);
}

void w2c_g3CitiesInN(W2cBridge *b, const uint8_t *records, int count)
{
    window_in(b, records, count < 0 ? 0 : count > W2C_GAME_CITIES ? W2C_GAME_CITIES : count);
}

void w2c_g3CitiesOut(W2cBridge *b, uint8_t *records)
{
    int16_t saved = b->rules.city_count;
    b->rules.city_count = W2C_GAME_CITIES;
    window_out(b, records, W2C_GAME_CITIES);
    b->rules.city_count = saved;
}

void w2c_g3WideCitiesIn(W2cBridge *b, const uint8_t *records)
{
    window_in(b, records + (size_t)W2C_GAME_CITIES * W2C_BRIDGE_CITY, WIDE - W2C_GAME_CITIES);
    memcpy(wide + W2C_GAME_CITIES, b->production, (WIDE - W2C_GAME_CITIES) * sizeof(wide[0]));
    window_in(b, records, W2C_GAME_CITIES);
    memcpy(wide, b->production, W2C_GAME_CITIES * sizeof(wide[0]));
    b->turn.production = wide;
}

void w2c_g3WideCitiesOut(W2cBridge *b, uint8_t *records)
{
    uint8_t *tail = records + (size_t)W2C_GAME_CITIES * W2C_BRIDGE_CITY;
    int16_t saved = b->rules.city_count;
    memcpy(b->production, wide, W2C_GAME_CITIES * sizeof(wide[0]));
    b->rules.city_count = W2C_GAME_CITIES;
    window_out(b, records, W2C_GAME_CITIES);
    window_in(b, tail, WIDE - W2C_GAME_CITIES);
    memcpy(b->production, wide + W2C_GAME_CITIES, (WIDE - W2C_GAME_CITIES) * sizeof(wide[0]));
    b->rules.city_count = WIDE - W2C_GAME_CITIES;
    window_out(b, tail, WIDE - W2C_GAME_CITIES);
    b->rules.city_count = saved;
}

void w2c_g3TraitsIn(W2cBridge *b, const uint8_t *traits)
{
    memcpy(b->traits, traits, sizeof(b->traits));
}

void w2c_g3ArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    /* The nine owner rows of unit strengths the stack lookup reads; the picked army is not used here. */
    static const int8_t strengths[9 * W2C_UNIT_TYPES] = {0};
    b->world.strength = strengths;
    w2c_bridgeArmiesIn(b, 1000, records);
    b->world.army_count = count;
}

void w2c_g3ArmiesOut(const W2cBridge *b, uint8_t *records)
{
    w2c_bridgeArmiesOut(b, 1000, records);
}

void w2c_g3MapOut(const W2cBridge *b, uint8_t *map, int rows)
{
    int n = rows < 0 ? 0 : rows > W2C_MAP_HEIGHT ? W2C_MAP_HEIGHT : rows;
    for (int i = 0; i < n * W2C_MAP_WIDTH; ++i) w2c_bridgePut(map, 2u * (unsigned)i, (int16_t)b->tiles[i]);
}

void w2c_g3TileListOut(const W2cBridge *b, uint8_t *list)
{
    for (unsigned i = 0; i < 8; ++i) {
        const W2cSelectedArmy *army = b->world.tile_armies[i];
        w2c_bridgePut(list, 4 * i, army ? (int16_t)(0x8880 + (army - b->armies) * W2C_BRIDGE_ARMY) : 0);
        w2c_bridgePut(list, 4 * i + 2, army ? 0x1e1d : 0);
    }
}

W2cNewWorld *w2c_g3NewWorld(W2cBridge *b, uint8_t *explored, uint8_t *overlay, uint8_t *fogCache)
{
    static W2cNewWorld world;
    memset(&world, 0, sizeof(world));
    world.explored = explored;
    world.overlay = overlay;
    if (fogCache != NULL)
        memcpy(world.viewport_dirty, fogCache, sizeof(world.viewport_dirty));
    b->turn.world_map = &world;
    return &world;
}
