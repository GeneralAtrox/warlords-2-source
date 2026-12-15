#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_G4_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_G4_H

#include "block_hooks.h"
#include "image_bridge.h"
#include "search.h"
#include "city_conquest.h"

/* Comparison library only, like image_bridge.h. It carries the original's movement memory (the 1d28 handles of
 * block_hooks.h) and the path-finder's scalar globals into the live W2cMovement and back. No game rule lives here.
 *
 *   weights  ds:0x3f86 block: 17472 words, column-major (x * 156 + y)     terrain  ds:0x3f82: 17472 bytes
 *   cache    ds:0x3f7e block: 20 slots of 214 bytes (W2cStoreEntry)       tiles    2e1d:0, 156 rows of 112 words
 * A field left NULL is neither read nor written. */
typedef struct W2cG4Image {
    uint8_t *weights, *terrain, *cache;
    uint8_t *ready;                                   /* ds:0xde */
    uint8_t *radius, *sea_penalty, *ai_distance;      /* ds:0x3f68, 0x3f6e, 0x3f70 */
    uint8_t *random_map, *last_player;                /* ds:0xe0, 0x3f6c */
    uint8_t *flag1de, *marked;                        /* ds:0x1de, 0x3f6a */
    const uint8_t *move_costs;                        /* ds:0x1274, move_cost_words words */
    int move_cost_words;
    const uint8_t *fill;                              /* ds:0x1288: move_cost[10], a byte */
    const uint8_t *random_costs;                      /* ds:0x1e0, twelve words */
    const uint8_t *hidden_map, *seen;                 /* 3c04:0x124, 29d9:0 */
    const uint8_t *side, *side_types, *human_override; /* 3c04:0x110, 3c04:0xd0, ds:0x836 */
    const uint8_t *tiles, *classes;                   /* 2e1d:0, 3c04:0x710 */
    const uint8_t *city_count, *cities;               /* 3c04:0x157b, 3c04:0x157d (65-byte records) */
    int city_records;                                 /* records the block holds (the original may index past the count) */
} W2cG4Image;

/* Load every field of the image that is set, into the bridge's wired W2cMovement and W2cSearch (edition 1.02). */
void w2c_g4In(W2cBridge *b, const W2cG4Image *image);
/* Write back the blocks and scalars the original may change (all that are set). */
void w2c_g4Out(const W2cBridge *b, const W2cG4Image *image);

/* The 12-byte move record (from, to, bonus, status) and path_bytes of its path (at most 200). */
void w2c_g4MoveIn(W2cMove *move, const uint8_t *record, const uint8_t *path, unsigned path_bytes);
void w2c_g4MoveOut(const W2cMove *move, uint8_t *record, uint8_t *path, unsigned path_bytes);

/* The memory manager's side of w2c_setMoveMemory and of the path-finder's locks. The live code asks for the
 * three blocks through movement->allocate: each becomes a w2c_blockAlloc block held by its handle global, zeroed
 * in the bridge too, and the third (the cache) is locked into lock[2], as the original's cache clear does. The
 * live prepare step (weights about to be built) locks the weights and the terrain into lock[0] and lock[1]. */
void w2c_g4Host(W2cBridge *b, W2cG4Image *image, uint8_t **handle[3], uint8_t **lock[3]);
/* Lock the three blocks' pointers: what 1d28 mem_lock leaves in ds:0x3f7a, 0x3f76 and 0x3f72. */
void w2c_g4Lock(uint8_t **handle[3], uint8_t **lock[3], unsigned first, unsigned last);


/* The computer side of the turn (W2cComputer, W2cCombat, W2cNewWorld) wired to the bridge for the city-conquest
 * functions: cities (positions, owners), defence and region follow the city table, unit_records is the original's
 * 29 type rows of 62 bytes. */
W2cTurn *w2c_g4Turn(W2cBridge *b, const uint8_t *unit_records);
/* The city table without its count word: n records, count taken from count_word (a word block) or n. */
void w2c_g4CitiesIn(W2cBridge *b, const uint8_t *count_word, const uint8_t *records, int n);
void w2c_g4CitiesOut(W2cBridge *b, uint8_t *records, int n);
/* The map words, all 156 rows, written back. */
void w2c_g4TilesOut(const W2cBridge *b, uint8_t *tiles);

#endif
