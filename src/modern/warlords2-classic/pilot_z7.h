#ifndef WARLORDS2_CLASSIC_PILOT_Z7_H
#define WARLORDS2_CLASSIC_PILOT_Z7_H
#include <stdint.h>

/* Block form of 1.02 6a89:008b (combat_setup). battle is the block at ds:0x41dd; the Z7_ offsets below are
   its fields (ds address minus 0x41dd). Roster entries are far pointers into the armies at 2e1d:0x8880, with
   the segment as relocated in the checker (0x1e1d); the city pointer's segment is 0x2c04 (3c04). */
void w2c_prepareLandBattleBlock(int16_t x, int16_t y, uint8_t *battle, const uint8_t *multiple,
                                const uint8_t *picked, const uint8_t *deltas, const uint8_t *command,
                                const uint8_t *flies, const uint8_t *sideInfo, const uint8_t *armyCount,
                                const uint8_t *grades, const uint8_t *classes, const uint8_t *cities,
                                const uint8_t *map, uint8_t *armies, uint8_t *itemCount, uint8_t *itemIds,
                                uint8_t *items, const uint8_t *armyTypes);

#define Z7_CITY 0x00      /* ds:0x41dd far pointer to the city record, or 0 */
#define Z7_Y 0x04         /* ds:0x41e1 four words */
#define Z7_X 0x0c         /* ds:0x41e9 four words */
#define Z7_SQUARES 0x14   /* ds:0x41f1 */
#define Z7_TILES 0x15     /* ds:0x41f2 four map words */
#define Z7_SIDE 0x1d      /* ds:0x41fa attacking side */
#define Z7_OWNER 0x1e     /* ds:0x41fb owner nibble of the tile */
#define Z7_AFLAG 0x1f     /* ds:0x41fc embarked attackers */
#define Z7_DFLAG 0x27     /* ds:0x4204 */
#define Z7_AALIVE 0x47    /* ds:0x4224 */
#define Z7_DALIVE 0x4f    /* ds:0x422c */
#define Z7_ATYPE 0x6f     /* ds:0x424c */
#define Z7_DTYPE 0x77     /* ds:0x4254 */
#define Z7_AREADY 0x97    /* ds:0x4274 */
#define Z7_DREADY 0x9f    /* ds:0x427c */
#define Z7_ASTR 0xbf      /* ds:0x429c */
#define Z7_DSTR 0xc7      /* ds:0x42a4 */
#define Z7_ACOUNT 0xe7    /* ds:0x42c4 */
#define Z7_DCOUNT 0xe8    /* ds:0x42c5 */
#define Z7_AROSTER 0xe9   /* ds:0x42c6 eight far pointers */
#define Z7_DROSTER 0x109  /* ds:0x42e6 32 far pointers */

/* Shared by pilot_z7.c and pilot_z7_b.c. */
typedef struct Z7Battle {
    int16_t x, y, cls;
    uint8_t *bt;
    const uint8_t *command, *sideInfo, *cities, *armyTypes, *rec;
    uint8_t *armies, *itemCount, *itemIds, *items;
} Z7Battle;

uint8_t *z7Army(const Z7Battle *b, uint16_t roster, int16_t i);
void z7Strengths(Z7Battle *b, int16_t ground);
#endif
