#include <stdio.h>
#include <string.h>

#include "dlane3_calls.h"
#include "dlane3_citytext.h"

enum { BLOCK_SIZE = 0x4000, FILE_SIZE = 8000, NAME_SIZE = 50 };
#define FRAME 0xf000  /* the segment of the original's EMS page frame */

void w2d_forgetCityTexts(uint8_t *loaded)
{
    l3_put(loaded, 0, 0);
}

void w2d_freeCityTexts(uint8_t **block)
{
    if (*block == NULL) return;
    w2c_blockFree(*block);
    *block = NULL;
}

/* Reads the file called text into the block; without it the game says so and ends. */
static int read_texts(uint8_t *block, const uint8_t *files, uint8_t *text)
{
    int16_t file = W2D_CALL(w2d_l3_openFile)(6, text, 0x8001);
    if (file < 0) {
        W2D_CALL(w2d_l3_formatName)(text + NAME_SIZE, W2D_CALL(w2d_l3_text)(l3_word(files, 4), 1, 0), text);
        W2D_CALL(w2d_l3_message)(text + NAME_SIZE, 0, 0);
        W2D_CALL(w2d_l3_exitGame)();
        return 0;
    }
    W2D_CALL(w2d_l3_readFile)(file, block, FILE_SIZE);
    W2D_CALL(w2d_l3_closeFile)(file);
    return 1;
}

void w2d_loadCityTexts(int16_t set, uint8_t *loaded, uint8_t **block, uint8_t *made, const uint8_t *files,
    uint8_t *text)
{
    if (l3_word(loaded, 0) == set) return;
    if (l3_word(made, 0) == 0 && l3_word(made, 2) == 0) {
        *block = w2c_blockAlloc(BLOCK_SIZE);
        l3_put(made, 2, FRAME);
    }
    l3_put(loaded, 0, set);
    W2D_CALL(w2d_l3_formatPair)(text, W2D_CALL(w2d_l3_text)(l3_word(files, 2), 0x16, (int16_t)(set - 1)),
        L3_DS(0x9bdf), L3_DS(0x9bdf));
    if (read_texts(*block, files, text))
        for (int i = 0; i < FILE_SIZE; i++)
            if ((*block)[i] == '|') (*block)[i] = 0;
    memset(text, 0, 2 * NAME_SIZE);
}

void w2d_findCityText(int16_t set, int16_t key, uint8_t *heading, uint8_t *first, uint8_t *second, uint8_t *loaded,
    uint8_t **block, uint8_t *made, const uint8_t *files, uint8_t *text)
{
    uint8_t *const parts[3] = {heading, first, second};
    char number[10];
    *second = *first = *heading = 0;
    w2d_loadCityTexts(set, loaded, block, made, files, text);
    const char *texts = (const char *)*block;
    snprintf(number, sizeof number, "%03d", key);
    for (int i = 0; i < FILE_SIZE; i++) {
        if (texts[i] != '#' || strcmp(texts + i + 1, number) != 0) continue;
        for (int part = 0; i < FILE_SIZE && part < 3; i++)
            if (texts[i] == 0) strcpy((char *)parts[part++], texts + i + 1);
        return;
    }
}
