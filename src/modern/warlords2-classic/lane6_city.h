#ifndef WARLORDS2_CLASSIC_LANE6_CITY_H
#define WARLORDS2_CLASSIC_LANE6_CITY_H

#include <stdint.h>

/* The city dialog's modes, map and rename (7204 and 7087, WARLORD2.EXE 1.02) in block form.
 * state is ds:0xe86: the production slot, ..., the mode, the all-cities flag, the city and the map view.
 * cities is the city table, 3c04:0x157d, 65 bytes a city. */

/* 7204:033b: Shows the city dialog in mode 0 (information) at the same map place. */
void w2c_switchCityDialogToInfoMode(const uint8_t *state);
/* 7204:0351: Shows the city dialog in mode 4 (sites) at the same map place. */
void w2c_switchCityDialogToSitesMode(const uint8_t *state);
/* 7204:0367: Shows the city dialog in mode 2 (production) at the same map place. */
void w2c_switchCityDialogToProdMode(const uint8_t *state);
/* 7204:037d: Shows the city dialog in mode 3 (vectoring) at the same map place. */
void w2c_switchCityDialogToVectorMode(const uint8_t *state);
/* 7204:0393: Shows the city dialog in mode 1 (buying) at the same map place. */
void w2c_switchCityDialogToBuildMode(const uint8_t *state);
/* 7204:206f: Rename cancelled: back to the buying mode. */
void w2c_cancelRenameCity(const uint8_t *state);
/* 7204:204d: Copies the typed name into the city, then back to the buying mode. */
void w2c_applyRenamedCity(const uint8_t *name, const uint8_t *state, uint8_t *cities);
/* 7204:2013: Asks for the city's new name. */
void w2c_promptRenameCity(const uint8_t *state, const uint8_t *cities);
/* 7204:1de4: Forgets the cached city or site picture and frees its memory. */
void w2c_freeCachedCityPicture(uint8_t *picture, uint8_t **handle);
/* 7204:02e1: Closes the city dialog; the first time in the tutorial it shows help page 25. */
void w2c_closeCityDialog(uint8_t *tutorial);
/* 7204:1a9b: Draws the dialog's map for its mode: the city, the owners or the vectoring. */
void w2c_drawCityStrategicMapMode(const uint8_t *state);
/* 7087:08e4: The vectoring map: the city's vectors, or every city's in mode 3 with all set. */
void w2c_drawCityVectorStrategicMap(const uint8_t *state);
/* 7087:0033: Shows the city the vectoring goes to. */
void w2c_jumpToVectorTargetCity(const uint8_t *state, const uint8_t *cities);
/* 7087:0064: Shows one of the cities that vector to this one. */
void w2c_jumpToVectorSourceCity(int16_t which, const uint8_t *state, const uint8_t *cities);
/* 7087:021d: Stops the city's vectoring and draws the dialog again. */
void w2c_redrawCityDialogSubpanel(const uint8_t *state, uint8_t *cities);

enum { L6_CD_SLOT = 0, L6_CD_MODE = 0xc, L6_CD_ALL = 0x10, L6_CD_CITY = 0x12, L6_CD_X = 0x14, L6_CD_Y = 0x16 };
enum { L6_CITY_BYTES = 65, L6_CITY_NAME = 4, L6_CITY_TYPES = 0x16, L6_CITY_VECTORING = 0x31, L6_CITY_TARGET_X = 0x33,
    L6_CITY_TARGET_Y = 0x35 };

#endif
