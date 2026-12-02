#ifndef WARLORDS2_DELUXE_MOVEMENT_H
#define WARLORDS2_DELUXE_MOVEMENT_H

#include <stdint.h>

enum { W2D_MAP_WIDTH = 112, W2D_MAP_HEIGHT = 156, W2D_PATH_LENGTH = 200,
       W2D_COST_STEPS = 100, W2D_CACHE_SLOTS = 20, W2D_PATH_END = 255 };

typedef struct { int16_t x, y; } W2DPoint;
typedef struct {
    W2DPoint from, to;
    int16_t bonus, status;
    uint8_t path[W2D_PATH_LENGTH];
} W2DMove;
typedef struct {
    int16_t count, status, bonus;
    W2DPoint from, to;
    uint8_t path[W2D_PATH_LENGTH];
} W2DRoute;
typedef struct { W2DRoute slots[W2D_CACHE_SLOTS]; } W2DRouteCache;
typedef struct {
    uint8_t terrain[W2D_MAP_WIDTH][W2D_MAP_HEIGHT];
    W2DRouteCache cache;
    int16_t weights[W2D_MAP_WIDTH][W2D_MAP_HEIGHT];
} W2DMovementFrame;

/* tile_bytes holds the original row-major, two-byte tile cells. For city border
 * probes, provide a full addressable DOS segment or use a city with x,y >= 1. */
typedef struct {
    const uint8_t *tile_bytes;
    const int8_t *tile_classes;
    const int16_t *class_costs;
} W2DTerrainTable;
/* The original move descriptor binds the caller's path buffer. W2DMove
 * instead owns its buffer when passed through the portable search API. */
typedef struct {
    W2DPoint from, to;
    int16_t bonus, status;
    uint8_t *path;
} W2DMoveData;
typedef struct {
    void *context;
    int16_t (*open)(void *, int16_t, const char *, uint16_t);
    int16_t (*read_line)(void *, int16_t, char *, uint16_t);
    void (*close)(void *, int16_t);
} W2DTerrainFile;
typedef struct { W2DPoint low, high; } W2DBounds;
typedef struct {
    W2DBounds active, limit;
    W2DPoint positive, negative;
    int16_t phase, scanned, reached, random_map, port_penalty;
} W2DScanState;
typedef struct { W2DPoint position; int8_t owner; } W2DCity;
typedef struct {
    const uint8_t *map_flags;      /* One byte per tile, in row-major order. */
    const W2DCity *cities;
    const int16_t *random_costs;
    int16_t city_count, side, computer_controlled, hidden_map;
    int16_t legality_set, terrain_player;
    void (*refresh_costs)(void *);
} W2DMovementWorld;
typedef struct {
    W2DMovementFrame *frame;
    int16_t ready, scan_radius;
    W2DTerrainTable table;
    void *context;
    W2DMovementFrame *(*allocate_frame)(void *);
    void (*set_legal)(void *, W2DMove *, int16_t);
    int16_t (*scan)(void *, W2DMove *, int16_t);
    void (*generate_path)(void *, W2DMove *);
    void (*reset_legal)(void *, W2DMove *, int16_t);
    W2DScanState search;
    W2DMovementWorld world;
} W2DPathfinder;

/* The terrain classes and destination cost are the values read from the game's
 * tile and movement tables. The source path is overwritten only on success. */
int16_t w2d_setShortDist(W2DMove *move, int16_t from_class, int16_t to_class, int16_t to_cost);
int16_t w2d_terrainInfo(uint8_t tile, int16_t *sea, int16_t *land);
int16_t w2d_terrainCost(const W2DMove *move, uint8_t tile, int16_t bonus, int16_t *stop_at_port);
/* terrain is x-major, with W2D_MAP_HEIGHT bytes per column. */
int16_t w2d_generateCosting(const W2DMove *move, const uint8_t *terrain,
                            int16_t movement_points, uint8_t *costs);
void w2d_clearStore(W2DRouteCache *cache, unsigned slot);
void w2d_clearStorePaths(W2DRouteCache *cache, int ready);
int16_t w2d_onStorePath(const W2DRouteCache *cache, W2DPoint from, unsigned slot);
int16_t w2d_checkThisStore(W2DRouteCache *cache, W2DMove *move, unsigned slot);
int16_t w2d_checkStore(W2DRouteCache *cache, W2DMove *move, int full);
void w2d_setStorePath(W2DRouteCache *cache, int16_t distance, const W2DMove *move, int full);
void w2d_andTrackIt(const W2DMove *move, void *context, void (*centre)(void *, int16_t, int16_t));
int16_t w2d_inPortCity(const W2DTerrainTable *table, int16_t x, int16_t y);
void w2d_setMoveMemory(W2DPathfinder *state);
W2DMovementFrame *w2d_lockMapSystem(W2DPathfinder *state);
void w2d_unlockMapSystem(void);
void w2d_trySweep1(W2DScanState *s, W2DMovementFrame *frame, const W2DMove *move);
void w2d_trySweep2(W2DScanState *s, W2DMovementFrame *frame, const W2DMove *move);
void w2d_trySweep3(W2DScanState *s, W2DMovementFrame *frame, const W2DMove *move);
void w2d_trySweep4(W2DScanState *s, W2DMovementFrame *frame, const W2DMove *move);
int16_t w2d_doScan(W2DPathfinder *state, const W2DMove *move, int16_t pass);
void w2d_generatePath(const W2DPathfinder *state, W2DMove *move);
void w2d_setMoveData(W2DMoveData *move, W2DPoint position, W2DPoint order,
                     int16_t bonus, int16_t status, uint8_t *path);
/* filename must hold directory, a backslash, TERRINFO.DAT and the NUL byte. */
void w2d_setupRandomMoveCost(int16_t *costs, const char *directory, char *filename,
                             const W2DTerrainFile *files);
void w2d_resetCity(W2DPathfinder *state, int16_t city, int16_t setup);
void w2d_resetLegal(W2DPathfinder *state, const W2DMove *move, int16_t setup);
void w2d_setLegal(W2DPathfinder *state, const W2DMove *move, int16_t distance);
void w2d_setTerrain(W2DPathfinder *state, int16_t player, int16_t forced);
int16_t w2d_testMovement(W2DPathfinder *state, W2DMove *move);
void w2d_scanThisArmyLoc(W2DPathfinder *state, int16_t radius, int16_t x, int16_t y,
                         int16_t status, int16_t bonus);

#endif
