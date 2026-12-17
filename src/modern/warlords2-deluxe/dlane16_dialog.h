#ifndef WARLORDS2_DELUXE_DLANE16_DIALOG_H
#define WARLORDS2_DELUXE_DLANE16_DIALOG_H

#include "dlane16_calls.h"
#include <string.h>

/* The "random scenario" dialog, number 41 (W2.EXE 2.2.4, a304; Randmap.cpp in Warlords III).
   dialog is ds:0x9830..0x988e: the dialog's own words, then the 82 bytes kept in random.opt and
   sent to the generator. network is ds:0x7840, seed the general dice seed. record is
   RANDMAP_RECORD bytes of scratch, cleared afterwards. */
enum {
    RANDMAP_DIALOG = 41, RANDMAP_BYTES = 0x5f, RANDMAP_RECORD = 30, RANDMAP_NAME = 10,
    RANDMAP_AREA = 0x00,     /* the slider the mouse went down on */
    RANDMAP_DONE = 0x02,     /* byte: the dialog is closed */
    RANDMAP_PIXEL = 0x03,    /* where the dragged slider is, or 0 */
    RANDMAP_SHOWN = 0x05,    /* four words, the values last drawn */
    RANDMAP_OPTIONS = 0x0d, RANDMAP_OPTION_BYTES = 0x52,
    RANDMAP_SIZE = 0x17, RANDMAP_SWITCH = 0x19,
    RANDMAP_RANDOM = 0x1b,   /* four words, set for "surprise me" */
    RANDMAP_VALUE = 0x23,    /* four words, the third the number of cities */
    RANDMAP_ARMIES = 0x2b, RANDMAP_CITIES = 0x35, RANDMAP_SHIELDS = 0x3f, RANDMAP_TERRAIN = 0x49,
    RANDMAP_SIZE_CITIES = 0x53, /* three words, the number of cities chosen for each size */
    RANDMAP_SCALE = 0x59, RANDMAP_LEAST = 0x5b, RANDMAP_MOST = 0x5d,
    SLIDER_LEFT = 0x142, SLIDER_LAST = 0x6b, SLIDER_CITIES = 2, SLIDERS = 4,
    BUTTON_UP = 0, BUTTON_LIT = 2, BUTTON_HELD = 10
};

static inline int16_t randWord(const uint8_t *dialog, int at)
{
    int16_t value;
    memcpy(&value, dialog + at, sizeof value);
    return value;
}

static inline void randPut(uint8_t *dialog, int at, int value)
{
    int16_t word = (int16_t)value;
    memcpy(dialog + at, &word, sizeof word);
}

/* Literals of the original's data segment, named where they are used. */
#define RANDMAP_DATA(offset) (0x45730000u + (offset))

/* dlane16_dialog.c */
void w2d_openRandmap(uint8_t *dialog, const uint8_t *network);
void w2d_randmapLegal(uint8_t *dialog, uint8_t *record);
void w2d_drawRandmap(uint8_t *dialog);
void w2d_randmapPrePost(int16_t stage, const uint8_t *network);
void w2d_randmapSets(uint8_t *dialog, uint8_t *record);

/* dlane16_options.c */
void w2d_initRandmap(uint8_t *dialog, const uint8_t *network);
int16_t w2d_randmapEvent(int16_t *event, uint8_t *dialog, const uint8_t *network, const uint8_t *typed, uint32_t *seed,
                         uint8_t *record);
int16_t w2d_setRandmapSlider(int16_t area, int16_t pixel, uint8_t *dialog);
void w2d_saveRandmapOptions(const uint8_t *dialog);
void w2d_startRandmap(uint8_t *dialog, uint32_t *seed);

#endif
