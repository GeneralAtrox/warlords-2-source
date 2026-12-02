#ifndef WARLORDS2_CLASSIC_MOVEMENT_H
#define WARLORDS2_CLASSIC_MOVEMENT_H

#include "path_cache.h"

enum { W2C_MAP_WIDTH = 112, W2C_MAP_HEIGHT = 156, W2C_MAX_COST = 100 };

/* The movement terrain grid is column-major. Path coordinates refer to its tiles. */
uint8_t w2c_terrainCost(const W2cMove *move, uint8_t terrain, int sea_bonus,
                        int16_t *stop_at_port);
int16_t w2c_generateCosting(const W2cMove *move, const uint8_t *terrain,
                            int16_t movement_points, uint8_t *costs);
int16_t w2c_lordsDirection(int16_t x1, int16_t y1, int16_t x2, int16_t y2);

/* Terrain IDs occupy the low byte of each row-major map word. Their classes
 * index move_cost. DOS uses classes 2 and 3 for the two kinds of water. */
typedef struct {
    const uint16_t *tiles;
    const uint8_t *classes;
    const int16_t *move_cost;
} W2cTerrainMap;

int16_t w2c_setShortDist(W2cMove *move, const W2cTerrainMap *map);

typedef struct W2cMovement W2cMovement;
struct W2cMovement {
    W2cPathCache *cache;
    int16_t *weights;
    uint8_t *terrain;
    W2cTerrainMap map;
    int16_t memory_ready, ai_scan_distance;
    /* The DOS dispatcher compares an uninitialized stack word to the Enter key.
     * Callers supply that observed word; zero disables the debug display. */
    int16_t debug_key;
    W2cMapDistance distance;
    /* The backing store is already supplied above. This hook implements the
     * allocator's three requests, if the host needs to allocate it lazily. */
    void (*allocate)(W2cMovement *, uint16_t bytes);
    void (*prepare)(W2cMovement *, W2cMove *, int16_t distance);
    int16_t (*scan)(W2cMovement *, W2cMove *, int16_t pass);
    void (*trace)(W2cMovement *, W2cMove *);
    void (*debug_trace)(W2cMovement *, W2cMove *);
    void (*reset)(W2cMovement *, W2cMove *);
    struct W2cSearch *search;
};

void w2c_setMoveMemory(W2cMovement *system);
int16_t w2c_testMovement(W2cMovement *system, W2cMove *move);
void w2c_scanThisArmyLoc(W2cMovement *system, int16_t distance, W2cPoint position,
                         int16_t status, int16_t bonus);

#endif
