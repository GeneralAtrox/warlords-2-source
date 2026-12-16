#ifndef WARLORDS2_CLASSIC_LANE6_CITY_OPS2_H
#define WARLORDS2_CLASSIC_LANE6_CITY_OPS2_H

#include <stdint.h>

/* The city dialog's picture file (7204, WARLORD2.EXE 1.02).
 * cache is ds:0xfc0: the picture loaded and whether its memory is there; handle is ds:0x4484, the memory of the file's 8000 bytes. */

/* 7204:1e02: Reads the picture's file into memory unless it is the picture already held; the bars in it become ends of
 * texts; waive=7204:1e92 an open that fails reaches the fatal-error handler, which ends the case;
 * waive=7204:1e9f same error path; waive=7204:1eae same error path; waive=7204:1ebb same error path */
void w2c_loadCityOrSitePicture(int16_t picture, uint8_t *cache, uint8_t *handle, uint8_t *lock, uint8_t *text,
    uint8_t *path, uint8_t *error);
/* 7204:1f06: Finds the picture's entry for the number and hands back its three texts. The ten-byte key can only take
 * the shortest of the traced texts. The stub of the sprintf place decodes every call with the first sprintf
 * callee named, so formatWord leads. */
void w2c_drawFramedCityPicture(int16_t picture, int16_t number, uint8_t *first, uint8_t *second, uint8_t *third,
    uint8_t *cache, uint8_t *handle, uint8_t *lock, uint8_t *text, uint8_t *path, uint8_t *error, uint8_t *key);

#endif
