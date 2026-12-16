#ifndef WARLORDS2_CLASSIC_ARMY_TYPE_STATS_H
#define WARLORDS2_CLASSIC_ARMY_TYPE_STATS_H

#include <stdint.h>

/* The army type table (ARMYTYPE.DAT): 29 rows of 62 bytes, the row's first word is the type id. Lane 2 rebuild
   of 7087:1128 (armytype_lock), 7087:138f, 7087:142c and 7087:14f4. */
enum { W2C_ARMY_TYPE_ROWS = 29, W2C_ARMY_TYPE_ROW_BYTES = 62 };

/* Index of the row whose id is `type`, W2C_ARMY_TYPE_ROWS when none matches (the original's loop counter). */
int16_t w2c_armyTypeFindRow(const uint8_t *table, int16_t type);

/* Block forms. `handle` is the original's ds:0xe88 handle (the table itself), `pointer` its locked far pointer
   ds:0x447c (block_hooks.h, convention 1). The lock is the handle read; a table that is already loaded needs no
   file work. */
int16_t w2c_getArmyTypeStatsAndPriceBlock(int16_t type, int16_t *p2, int16_t *p3, int16_t *p4, int16_t *p5,
                                          int16_t *p6, uint8_t **handle, uint8_t **pointer);
void w2c_getArmyTypeStatsBlock(int16_t type, int16_t *p2, int16_t *p3, int16_t *p4, int16_t *p5,
                               uint8_t **handle, uint8_t **pointer);
/* Returns the offset of the name buffer (ds:0x4468), the original's DX:AX with DX = ds. */
uint16_t w2c_getArmyTypeNameBlock(int16_t type, uint8_t *nameBuffer, uint8_t **handle, uint8_t **pointer);

#ifdef W2C_COMPARE
/* 7087:1128 with its callees run as the original (only the compare build has them). */
void w2c_lockArmyTypeTableBlock(uint8_t **handle, uint8_t **pointer, uint8_t *pathBuffer, const uint8_t *terrain,
                                const uint8_t *fileIndex);
#endif

/* Game side: the table the entry points read. NULL (the default) means the live game's w2c_game.types. */
void w2c_setArmyTypeTable(const uint8_t *table);

#endif
