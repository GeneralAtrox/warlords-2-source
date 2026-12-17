#ifndef W2D_DLANE3_CITY_H
#define W2D_DLANE3_CITY_H

#include <stdint.h>

/* The city dialog (77f6, W2.EXE 2.2.4; dialog 9): opening, closing and its five modes.
 * dialog is ds:0xf10: the mode (0 city, 1 city history, 2 production, 3 vectoring, 4 site), a word, 0, the city or
 * site, its square x and y, and the type in production or -1. files is ds:0xaf, the handles of two string files. */

/* 77f6:0000: Opens the city dialog, or changes it, for the city or site nearest to a square: any city in mode 0,
 * else the side's own. Nothing to do when it shows that already. The tutorial tells about the dialog, and about
 * vectoring from two cities on. */
void w2d_openCityDialog(int16_t mode, int16_t x, int16_t y, uint8_t *dialog, uint8_t *state,
    const uint8_t *opened, const uint8_t *side, const uint8_t *sides, const uint8_t *files);
/* 77f6:01f9: Closes the city dialog and redraws the main screen; the first time the tutorial tells what comes
 * next. */
void w2d_closeCityDialog(uint8_t *state, const uint8_t *files);
/* 77f6:0258: Turns the city dialog to the city. */
void w2d_switchCityDialogToInfoMode(const uint8_t *dialog);
/* 77f6:0290: Turns the city dialog to production. */
void w2d_switchCityDialogToProdMode(const uint8_t *dialog);
/* 77f6:02b2: Turns the city dialog to vectoring. */
void w2d_switchCityDialogToVectorMode(const uint8_t *dialog);
/* 77f6:02d4: Turns the city dialog to the city's history. */
void w2d_switchCityDialogToBuildMode(const uint8_t *dialog);
/* 77f6:027a: Turns the city dialog to the sites. */
void w2d_switchCityDialogToSitesMode(const uint8_t *dialog);
/* 77f6:1ad1: Empties the texts of the mode the city dialog was in and turns its buttons and areas off. */
void w2d_clearCityDialogTexts(const uint8_t *dialog);
/* 77f6:1dad: The dialog's strategic map, as the mode wants it. */
void w2d_drawCityStrategicMapMode(const uint8_t *dialog);
/* 77f6:1e10: A click on the dialog's strategic map: the right button tells what it is for, the others choose a
 * city or site or go to production and vectoring. */
void w2d_handleCityStrategicMapClick(int16_t x, int16_t y, int16_t button, const uint8_t *dialog, uint8_t *popup,
    const uint8_t *state, const uint8_t *view, const uint8_t *files);

#endif
