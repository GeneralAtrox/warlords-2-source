#include "pilot_y.h"
#include "path_cache.h"
#include "pilot_a.h"
#include "image_bridge.h"

/* 1.02 1555:109d (FUN_1555_109d): 1 when the tile (x, y) touches a city tile on its left or above (moving x or y
   back onto the city's corner) and then a walk along the direction list at ds:0x1f8 (words, ended by -1) reaches
   a tile of class 1, 2 or 3 (water); 0 when a step is refused. Runs the live w2c_inPortCity (the list is its
   fixed perimeter walk). */
int16_t w2c_inPortCityBlock(int16_t x, int16_t y, const uint8_t *tiles, const uint8_t *classes,
                            const uint8_t *portDirs)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cPoint at = {x, y};
    (void)portDirs;
    image.tiles = tiles;
    image.classes = classes;
    w2c_bridgeMovementIn(b, &image);
    return w2c_inPortCity(&b->movement.map, at);
}

/* 1.02 1555:0bde (path_mark_cities): marks the four tiles of the city at move `to` (entering nonzero: found by
   scanning the cities from the last, remembered in ds:0x3f6a) or the remembered city (entering zero) in the terrain
   block: fill byte ds:0x1288, then 0x18 when the tile is a port, 0 for a city of another side (leaving) and 0x80
   on all. ds:0x1de takes `entering`. cities are the block at 2c04:157d (0x41 bytes each, x and y words first).
   Runs the live w2c_resetLegal (the corner offsets and port walk are its fixed tables). */
void w2c_resetLegalBlock(const uint8_t *move, int16_t entering, uint8_t *flag1de, uint8_t *marked, uint8_t *terrain,
                         const uint8_t *tiles, const uint8_t *classes, const uint8_t *cityCount,
                         const uint8_t *cities, const uint8_t *side, const uint8_t *fill, const uint8_t *dx,
                         const uint8_t *dy, const uint8_t *portDirs, const uint8_t *randomMap)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    (void)dx;
    (void)dy;
    (void)portDirs;
    image.terrain = terrain;
    image.flag1de = flag1de;
    image.marked = marked;
    image.fill = fill;
    image.random_map = (uint8_t *)randomMap;
    image.tiles = tiles;
    image.classes = classes;
    image.city_count = cityCount;
    image.cities = cities;
    image.city_records = 10;
    image.side = side;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, NULL, W2C_PATH_LENGTH);
    w2c_resetLegal(&b->movement, &m, entering);
    w2c_bridgeMovementOut(b, &image);
}

/* 1.02 1555:08bf (path_prepare_grid): sets the sea-crossing penalty ds:0x3f6e (10, 20 when the target is water
   of class 2 or 3, only for move mode 1) and the weight word of every cell: 0x7530 open, 0x7531 blocked. Mode 1
   blocks cells without bits 1..7 (land), mode 0 cells without bit 8, others city cells without land bits; cells
   not seen (bit 5 of the seen byte) are blocked on a human turn with hidden map unless on the move's own row or
   column (mode 1: only its target). Runs the live w2c_setLegal. */
void w2c_setLegalBlock(const uint8_t *move, const uint8_t *hiddenMap, uint8_t *terrain, uint8_t *weights,
                       uint8_t *seaPenalty, const uint8_t *tiles, const uint8_t *classes, const uint8_t *seen,
                       const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                       uint8_t *flag1de, uint8_t *marked, const uint8_t *cityCount, const uint8_t *cities,
                       const uint8_t *fill, const uint8_t *dx, const uint8_t *dy, const uint8_t *portDirs)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    (void)dx;
    (void)dy;
    (void)portDirs;
    image.weights = weights;
    image.terrain = terrain;
    image.sea_penalty = seaPenalty;
    image.flag1de = flag1de;
    image.marked = marked;
    image.fill = fill;
    image.hidden_map = hiddenMap;
    image.seen = seen;
    image.side = side;
    image.side_types = sideTypes;
    image.human_override = humanOverride;
    image.tiles = tiles;
    image.classes = classes;
    image.city_count = cityCount;
    image.cities = cities;
    image.city_records = 10;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, NULL, W2C_PATH_LENGTH);
    w2c_setLegal(&b->movement, &m, 0);
    w2c_bridgeMovementOut(b, &image);
}

/* 1.02 1555:0d9e (path_build_cost_grid): rebuilds the terrain block for `player` (unless that player's grid is
   current and `forced` is zero). Sets ds:0xe0 for player 14 (random map), locks the weights (0x3f86 to 0x3f7a) and
   terrain (0x3f82 to 0x3f76) blocks, and for each cell stores the cost: 1 when any of the low five seen bits is
   set, else a byte of the cost table (ds:0x1e0 random-map, ds:0x1274) indexed by tile class; then flags by class
   (1: 0x18, 2/3: 8, 4: 0x40, 5: 0x20, 10 a city: 0 when owned by another side, else 0x18 at a port, and 0x80) and
   0x10 for tiles with bit 15. Finally the four tiles of each remaining port city that is not a city class tile
   get 0x18. Runs the live w2c_setTerrain; the memory-manager locks of a rebuild are the pointer copies here. */
void w2c_setTerrainBlock(int16_t player, int16_t forced, uint8_t *ready, uint8_t *lastPlayer, uint8_t *randomMap,
                         uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t **grid,
                         uint8_t **terrain, uint8_t **cache, const uint8_t *tiles, const uint8_t *classes,
                         const uint8_t *seen, const uint8_t *randomCosts, const uint8_t *costs,
                         const uint8_t *cityCount, const uint8_t *cities, const uint8_t *portDirs)
{
    W2cBridge *b = w2c_bridgeReset();
    uint8_t **handle[3] = {gridHandle, terrainHandle, cacheHandle};
    uint8_t **lock[3] = {grid, terrain, cache};
    W2cMovementImage image = {0};
    int16_t before = w2c_bridgeWord(lastPlayer, 0);
    (void)portDirs;
    image.weights = *gridHandle;
    image.terrain = *terrainHandle;
    image.cache = *cacheHandle;
    image.ready = ready;
    image.last_player = lastPlayer;
    image.random_map = randomMap;
    image.tiles = tiles;
    image.classes = classes;
    image.seen = seen;
    image.random_costs = randomCosts;
    image.move_costs = costs;
    image.move_cost_words = 12;
    image.city_count = cityCount;
    image.cities = cities;
    image.city_records = 10;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementHost(b, &image, handle, lock);
    w2c_setTerrain(&b->movement, player, forced);
    if (forced != 0 || before != player)
        w2c_bridgeMovementLock(handle, lock, 0, 1);
    w2c_bridgeMovementOut(b, &image);
}
