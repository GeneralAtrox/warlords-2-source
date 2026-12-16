#ifndef WARLORDS2_CLASSIC_SAVE_GAME_WRITER_H
#define WARLORDS2_CLASSIC_SAVE_GAME_WRITER_H

#include <stdint.h>

/* Writing saved games and the slot names (7721, WARLORD2.EXE 1.02).
 * games is ds:0x4712: ten used flags, then ten 15-byte names; maps is the same table at ds:0x4672. */

/* 7721:0a46: Writes a saved game: the record, the scenario, the armies, both map layers, the history and picture files,
 * the computer players. */
void w2c_saveGameToSlotOrFile(uint32_t name, int16_t to_file, uint32_t path, const uint8_t *slots, uint8_t *games,
    const uint8_t *record, const uint8_t *scenario, const uint8_t *armies, const uint8_t *overlay, uint8_t *seen,
    uint8_t *work);
/* 7721:0d61: Copies a file in 30000-byte pieces. */
void w2c_copySaveCompanionFile(uint32_t source, uint32_t target);
/* 7721:0e42: How many random map slots are used. */
int16_t w2c_countUsedSavedMaps(const uint8_t *used);
/* 7721:0f4c: Writes SAVEINFO.DAT: used flag, length and name per slot, blanks as underscores. */
void w2c_writeSavedGameNames(const uint8_t *games, uint8_t *work);

/* 7721:0f4c and 7721:1116 for either table: FILE.DAT group 4 names SAVEINFO.DAT, group 5 MAPINFO.DAT. */
void w2c_writeSlotNames(int16_t group, const uint8_t *table, uint8_t *work);

#endif
