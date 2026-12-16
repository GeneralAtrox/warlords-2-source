#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_H

#include "game_world.h"
#include "production.h"
#include "block_hooks.h"
#include "search.h"
#include "city_conquest.h"
#include "computer.h"
#include "combat.h"
#include "random.h"
#include <stdint.h>

/* Comparison library only (W2C_COMPARE). A pilot wrapper takes the original's
 * memory as blocks with the DOS byte layout; the bridge turns those blocks
 * into the live game's structures, the wrapper calls the LIVE function, and
 * the bridge writes the changed fields back. No game rule lives here: only
 * the record layouts that game_world.c and game_files.c read.
 *
 * Layouts (scenario segment 3c04 unless noted):
 *   armies  2e1d:0x8880, 22-byte records (count word 3c04:0x181)
 *   cities  0x157b: count word, then 65-byte records
 *   sites   0x80f: count word, then 31-byte records
 *   items   0xce9: 22 records of 29 bytes
 *   sides   0x185: eight 20-byte records (gold +0, home +4, capitol +0xe)
 *   map     2e1d:0, row-major tile words, 112 per row
 *   classes 0x710, 256 terrain classes */

enum { W2C_BRIDGE_ARMY = 22, W2C_BRIDGE_CITY = 65, W2C_BRIDGE_SITE = 31, W2C_BRIDGE_ITEM = 29,
       W2C_BRIDGE_SIDE = 20 };

typedef struct W2cBridge {
    W2cTurn turn;
    W2cArmyWorld world;
    W2cSelection selection;
    W2cMovement movement;
    W2cSearch rules;
    W2cPathCache cache;
    W2cCity cities[W2C_GAME_CITIES];
    W2cCityProduction production[W2C_GAME_CITIES];
    uint8_t defence[W2C_GAME_CITIES], region[W2C_GAME_CITIES];
    W2cSelectedArmy armies[1000];
    W2cSite sites[W2C_GAME_SITES];
    uint8_t site_contents[W2C_GAME_SITES], site_guards[W2C_GAME_SITES];
    W2cItem items[22];
    uint8_t diplomacy[80], fly[W2C_UNIT_TYPES], traits[W2C_UNIT_TYPES * 6];
    uint16_t tiles[W2C_GAME_CELLS];
    uint8_t terrain[W2C_GAME_CELLS];
    int16_t weights[W2C_GAME_CELLS];
    uint8_t classes[256];
} W2cBridge;

/* The one bridge, zeroed and wired as w2c_gameConnect wires w2c_game:
 * turn -> world -> selection -> movement -> rules, cities, production,
 * armies (capacity 1000, count 0), sites, items, diplomacy and fly flags. */
W2cBridge *w2c_bridgeReset(void);

int16_t w2c_bridgeWord(const uint8_t *p, unsigned offset);
void w2c_bridgePut(uint8_t *p, unsigned offset, int16_t value);
W2cPoint w2c_bridgePoint(const uint8_t *p, unsigned offset);
void w2c_bridgePutPoint(uint8_t *p, unsigned offset, W2cPoint value);

/* Army records: count of them from records (the count word is the caller's). */
void w2c_bridgeArmyIn(W2cSelectedArmy *army, const uint8_t *record);
void w2c_bridgeArmyOut(const W2cSelectedArmy *army, uint8_t *record);
void w2c_bridgeArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records);
void w2c_bridgeArmiesOut(const W2cBridge *b, int16_t count, uint8_t *records);
/* The city table at 3c04:0x157b (count word first): positions, owners,
 * defence, region and production. Out writes only those fields back. */
void w2c_bridgeCitiesIn(W2cBridge *b, const uint8_t *table);
void w2c_bridgeCitiesOut(const W2cBridge *b, uint8_t *table);
/* The site table at 3c04:0x80f (count word first). */
void w2c_bridgeSitesIn(W2cBridge *b, const uint8_t *table);
void w2c_bridgeSitesOut(const W2cBridge *b, uint8_t *table);
/* The 22 item records at 3c04:0xce9. */
void w2c_bridgeItemsIn(W2cBridge *b, const uint8_t *records);
void w2c_bridgeItemsOut(const W2cBridge *b, uint8_t *records);
/* The eight side records at 3c04:0x185: gold, home and capitol. */
void w2c_bridgeSidesIn(W2cBridge *b, const uint8_t *sides);
void w2c_bridgeSidesOut(const W2cBridge *b, uint8_t *sides);
/* Raw records omit the leading DOS count word. */
void w2c_bridgeCitiesRawIn(W2cBridge *b, int16_t count, const uint8_t *records);
void w2c_bridgeCitiesRawOut(const W2cBridge *b, int16_t count, uint8_t *records);
void w2c_bridgeSitesRawIn(W2cBridge *b, int16_t count, const uint8_t *records);
void w2c_bridgeClassesIn(W2cBridge *b, const uint8_t *classes);
/* Eight words each: active 3c04:0x137, levels 0xd0, order 0x163. */
void w2c_bridgeWords8(int16_t *out, const uint8_t *words);
void w2c_bridgePutWords8(uint8_t *words, const int16_t *in);

/* The first N tile words of a map block (row-major, two bytes a tile), in and back out. */
void w2c_bridgeTilesIn(W2cBridge *b, const uint8_t *map, unsigned words);
void w2c_bridgeTilesOut(const W2cBridge *b, uint8_t *map, unsigned words);

enum { W2C_BRIDGE_CARRIED = 30, W2C_BRIDGE_NAME = 32, W2C_BRIDGE_ITEM_BASE = 9 };

void w2c_bridgeCarriedIn(W2cBridge *b, const uint8_t *count, const uint8_t *ids, const uint8_t *names);
void w2c_bridgeCarriedOut(const W2cBridge *b, uint8_t *count, uint8_t *ids, uint8_t *names);

/* The far-pointer list at ds:0x5e1e that armies_at_tile fills (offset word, segment word, eight cells),
   from the slots the live w2c_armiesAtTile left in world.tile_armies. */
void w2c_bridgeArmyListOut(const W2cBridge *b, uint8_t *list);
/* The offset a live army has in the DOS armies segment (2e1d:0x8880 + 22 * index). */
uint16_t w2c_bridgeArmyOffset(const W2cBridge *b, const W2cSelectedArmy *army);

/* Production for 105 records, production kept in a table of 105 that
 * b->turn.production points to (index 100 and over are the standard producers). */
void w2c_bridgeWideCitiesIn(W2cBridge *b, const uint8_t *records);
void w2c_bridgeWideCitiesOut(W2cBridge *b, uint8_t *records);
/* Unit traits (six bytes per type, ds:0x45c4): as many as the bridge holds. */
void w2c_bridgeTraitsIn(W2cBridge *b, const uint8_t *traits);
/* All 1000 army records at 2e1d:0x8880, whatever the count word says;
 * the count is set to count. */
void w2c_bridgeFullArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records);

/* The hidden-map flags (row-major, 112 per row, bit 5 visible) as the one the live code reads, with the
 * selection's tile_visible answering from them. */
void w2c_bridgeVisibilityIn(W2cBridge *b, const uint8_t *flags);
/* The new-world state (one static block) with the exploration buffer (one byte per tile, the side bits), the overlay
 * (the original's "seen" bytes) and the 81-byte fog cache wired in; b->turn.world_map points at it. */
W2cNewWorld *w2c_bridgeNewWorld(W2cBridge *b, uint8_t *explored, uint8_t *overlay, uint8_t *fogCache);

/* Movement and search. Carries the original's movement memory (the 1d28 handles of
 * block_hooks.h) and the path-finder's scalar globals into the live W2cMovement and back. No game rule lives here.
 *
 *   weights  ds:0x3f86 block: 17472 words, column-major (x * 156 + y)     terrain  ds:0x3f82: 17472 bytes
 *   cache    ds:0x3f7e block: 20 slots of 214 bytes (W2cStoreEntry)       tiles    2e1d:0, 156 rows of 112 words
 * A field left NULL is neither read nor written. */
typedef struct W2cMovementImage {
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
} W2cMovementImage;

/* Load every field of the image that is set, into the bridge's wired W2cMovement and W2cSearch (edition 1.02). */
void w2c_bridgeMovementIn(W2cBridge *b, const W2cMovementImage *image);
/* Write back the blocks and scalars the original may change (all that are set). */
void w2c_bridgeMovementOut(const W2cBridge *b, const W2cMovementImage *image);

/* The 12-byte move record (from, to, bonus, status) and path_bytes of its path (at most 200). */
void w2c_bridgeMovementMoveIn(W2cMove *move, const uint8_t *record, const uint8_t *path, unsigned path_bytes);
void w2c_bridgeMovementMoveOut(const W2cMove *move, uint8_t *record, uint8_t *path, unsigned path_bytes);

/* The memory manager's side of w2c_setMoveMemory and of the path-finder's locks. The live code asks for the
 * three blocks through movement->allocate: each becomes a w2c_blockAlloc block held by its handle global, zeroed
 * in the bridge too, and the third (the cache) is locked into lock[2], as the original's cache clear does. The
 * live prepare step (weights about to be built) locks the weights and the terrain into lock[0] and lock[1]. */
void w2c_bridgeMovementHost(W2cBridge *b, W2cMovementImage *image, uint8_t **handle[3], uint8_t **lock[3]);
/* Lock the three blocks' pointers: what 1d28 mem_lock leaves in ds:0x3f7a, 0x3f76 and 0x3f72. */
void w2c_bridgeMovementLock(uint8_t **handle[3], uint8_t **lock[3], unsigned first, unsigned last);


/* The computer side of the turn (W2cComputer, W2cCombat, W2cNewWorld) wired to the bridge for the city-conquest
 * functions: cities (positions, owners), defence and region follow the city table, unit_records is the original's
 * 29 type rows of 62 bytes. */
W2cTurn *w2c_bridgeCombatTurn(W2cBridge *b, const uint8_t *unit_records);
/* The city table without its count word: n records, count taken from count_word (a word block) or n. */
void w2c_bridgeCombatCitiesIn(W2cBridge *b, const uint8_t *count_word, const uint8_t *records, int n);
void w2c_bridgeCombatCitiesOut(W2cBridge *b, uint8_t *records, int n);

/* Computer players. The DOS player
 * record is 1,068 bytes: 43 settings words, five 100-byte city arrays (role +0x56, turns held +0xba, flags
 * +0x11e, garrison +0x182, reserve +0x1e6), the plan count word +0x24a, four 92-byte plans from +0x24c and 56
 * opponent words from +0x3bc. No game rule lives here. */
enum { W2C_AI_PLAYER_BYTES = 1068 };

typedef struct W2cAiImage {
    W2cBridge *b;
    W2cNewWorld nw;
    W2cComputer ai;
    W2cRandom random;
    int8_t grades[8 * 29];
    int records;
} W2cAiImage;

/* w2c_bridgeReset plus a zeroed W2cNewWorld and W2cComputer wired to the turn. */
W2cAiImage *w2c_bridgeAiReset(void);
/* The same W2cAiImage, as last reset. */
W2cAiImage *w2c_bridgeAiSelf(void);
void w2c_bridgeAiPlayerIn(W2cAiImage *g, int side, const uint8_t *record);
void w2c_bridgeAiPlayerOut(const W2cAiImage *g, int side, uint8_t *record);
/* The city table plus the region byte (+0x2f) that lives in W2cNewWorld. records is how many 65-byte records the
 * caller's block holds: all of them load, whatever the count word says. */
void w2c_bridgeAiCitiesIn(W2cAiImage *g, const uint8_t *table, int records);
void w2c_bridgeAiCitiesOut(W2cAiImage *g, uint8_t *table);

/* Sixteen words at 3c04:0x137: active sides 0..7 then order 0..7. */
void w2c_bridgeAiActiveIn(W2cAiImage *g, const uint8_t *words16);

/* The neighbour and cost bytes (3 city-indexed 6-byte rows, costs +0x258) at ds:0x40ea; call after the cities. */
void w2c_bridgeLinksIn(W2cNewWorld *world, const uint8_t *links, int n);

/* count little-endian words to or from an int16_t array. */
void w2c_bridgeWordsIn(int16_t *out, const uint8_t *p, int count);
void w2c_bridgeWordsOut(uint8_t *p, const int16_t *in, int count);

/* Only the tile words under the loaded cities, from a map block laid out as the original's (112 words a row). */
void w2c_bridgeAiCityTiles(W2cAiImage *g, const uint8_t *map);
/* Writes the loaded records back to a raw block (no count word). */
void w2c_bridgeAiCitiesRawOut(W2cAiImage *g, uint8_t *records);
/* City records with no count word in front (3c04:0x157d), count of them. */
void w2c_bridgeAiCitiesRaw(W2cAiImage *g, const uint8_t *records, int count);

/* The gold word of the first count 20-byte side records. */
void w2c_bridgeAiGoldIn(W2cAiImage *g, const uint8_t *sides, int count);
void w2c_bridgeAiGoldOut(const W2cAiImage *g, uint8_t *sides, int count);

/* w2c_bridgeAiReset, then the side's player record from a block of `bytes` bytes (zero past its end, when the
 * caller's block is shorter than the 1,068-byte record), with `side` as the current side. */
W2cAiImage *w2c_bridgeAssaultPlayerIn(int side, const uint8_t *ai, unsigned bytes);
/* The side's player record back into the first `bytes` bytes of the block. */
void w2c_bridgeAssaultPlayerOut(const W2cAiImage *g, int side, uint8_t *ai, unsigned bytes);

/* The route table the far pointer ds:0x4102 points at: words +0 (reached) and +200 (cost) per city, and +400
 * (expanded). Out writes reached and cost for every city and expanded (= reached) for the first `expanded`. */
void w2c_bridgeRoutesIn(W2cAssaultRoutes *routes, const uint8_t *table);
void w2c_bridgeRoutesOut(const W2cAssaultRoutes *routes, uint8_t *table, int expanded);

/* Capture and loot records:
 *   cities  n 65-byte records without their count word (3c04:0x157d), the count taken as n
 *   units   the original's 29 type rows of 62 bytes (w2c_armytypeLookup reads them)
 *   side    3c04:0x110; sides 3c04:0x185 (gold word of eight 20-byte records); scores 3c04:0x10e3 (eight words)
 *   links   the neighbour bytes at ds:0x40ea (six per city, costs 0x258 further on), NULL for none
 *   loot    the loot list at ds:0x410e (see w2c_bridgeLootListIn) */
W2cBridge *w2c_bridgeLootIn(W2cRandom *r, const uint8_t *side, const uint8_t *sides, const uint8_t *scores,
                     const uint8_t *units, const uint8_t *cities, int n, const uint8_t *links, const uint8_t *loot);
void w2c_bridgeLootOut(W2cBridge *b, uint8_t *sides, uint8_t *scores, uint8_t *cities, int n, uint8_t *loot);
/* The loot list at ds:0x410e (20 bytes: three values, total, first slot, count, three unit ids). */
void w2c_bridgeLootListIn(W2cTurn *t, const uint8_t *list);
void w2c_bridgeLootListOut(const W2cTurn *t, uint8_t *list);

/* The battle record at ds:0x41fa: counts +0xca/+0xcb; per attacker (8) and defender (32) the flag (+0x2/+0xa,
   the ship), survivor (+0x2a/+0x32), type (+0x52/+0x5a) and strength (+0xa2/+0xaa) bytes and the army far
   pointers (+0xcc/+0xec, offsets into 2e1d:0x8880). */
void w2c_bridgeBattleIn(W2cBattle *battle, const uint8_t *record);
/* The loss tallies at 3c04:0x1163: [side][opponent][entry] words, 8 x 8 x 5. */
void w2c_bridgeLossesIn(W2cTurn *t, const uint8_t *losses);
void w2c_bridgeLossesOut(const W2cTurn *t, uint8_t *losses);

#endif
