#ifndef WARLORDS2_CLASSIC_PATH_CACHE_H
#define WARLORDS2_CLASSIC_PATH_CACHE_H

#include <stdint.h>

enum {
    W2C_CACHE_SLOTS = 20,
    W2C_PATH_LENGTH = 200,
    W2C_END_OF_PATH = 255
};

typedef struct {
    int16_t x, y;
} W2cPoint;

typedef struct {
    int16_t count, status, bonus;
    W2cPoint from, to;
    uint8_t path[W2C_PATH_LENGTH];
} W2cStoreEntry;

typedef struct {
    W2cStoreEntry slot[W2C_CACHE_SLOTS];
} W2cPathCache;

typedef struct {
    W2cPoint from, to;
    int16_t bonus, status;
    uint8_t path[W2C_PATH_LENGTH];
} W2cMove;

/* The Classic executable dispatches the distance calculation through a pointer. */
typedef int16_t (*W2cMapDistance)(int16_t to_x, int16_t to_y, int16_t from_x, int16_t from_y);
int16_t w2c_lordsDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2);

/* Direct slot arguments are in [0, W2C_CACHE_SLOTS). */
void w2c_clearStore(W2cPathCache *cache, unsigned slot);
void w2c_clearStorePaths(W2cPathCache *cache, int movement_memory_ready);
int w2c_lordsCurmv0(W2cPoint *point, uint8_t direction);
int w2c_onStorePath(const W2cPathCache *cache, W2cPoint from, unsigned slot);
int w2c_checkThisStore(W2cPathCache *cache, W2cMove *move, unsigned slot);
int w2c_checkStore(W2cPathCache *cache, W2cMove *move, int full);
void w2c_setStorePath(W2cPathCache *cache, int16_t distance, const W2cMove *move,
                      int full, W2cMapDistance map_distance);

#endif
