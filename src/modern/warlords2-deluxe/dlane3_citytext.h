#ifndef W2D_DLANE3_CITYTEXT_H
#define W2D_DLANE3_CITYTEXT_H

#include <stdint.h>

/* The texts about cities and sites (77f6, W2.EXE 2.2.4): a 16 KB block with one text file of them.
 * loaded is ds:0xfa6, the file that is in the block; made is ds:0xfaa, 0 until the block was made. */

/* 77f6:2814: Nothing is in the block. */
void w2d_forgetCityTexts(uint8_t *loaded);
/* 77f6:281f: Frees the block. */
void w2d_freeCityTexts(uint8_t **block);
/* 77f6:283b: Reads text file set of the scenario into the block, unless it is there, and ends its texts at each |.
 * Without the file the game says so and ends. The original keeps the block's frame address in made. text is 100
 * bytes, left 0. */
void w2d_loadCityTexts(int16_t set, uint8_t *loaded, uint8_t **block, uint8_t *made, const uint8_t *files,
    uint8_t *text);
/* 77f6:293e: The heading and two lines of text number key in file set, read when it is not in the block; all empty
 * when it has no such text. */
void w2d_findCityText(int16_t set, int16_t key, uint8_t *heading, uint8_t *first, uint8_t *second,
    uint8_t *loaded, uint8_t **block, uint8_t *made, const uint8_t *files, uint8_t *text);

#endif
