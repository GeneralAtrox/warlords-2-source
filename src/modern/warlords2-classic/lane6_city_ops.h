#ifndef WARLORDS2_CLASSIC_LANE6_CITY_OPS_H
#define WARLORDS2_CLASSIC_LANE6_CITY_OPS_H

#include <stdint.h>

/* The city dialog's opening, buttons and clicks (7204, WARLORD2.EXE 1.02) in block form.
 * state is ds:0xe86 as in lane6_city.h, and the sub-mode (+0xe) and the vectoring flag (+0x18) too; sites is 3c04:0x811, 31 bytes a site. */

/* 7204:1afa: A click on the dialog's map: the pop-up with the button, else the dialog goes to the place or the vector
 * is set. */
void w2c_handleCityStrategicMapClick(int16_t x, int16_t y, int16_t button, const uint8_t *state, uint8_t *hint,
    uint8_t *mouse);
/* 7204:1c35: A click on a production slot: the army's information, or the pop-up for an empty slot or another side's
 * city. */
void w2c_handleCityProdSlotClick(int16_t x, int16_t y, uint8_t *hint, const uint8_t *state, uint8_t *side,
    const uint8_t *flag, const uint8_t *tiles, const uint8_t *map, const uint8_t *cities);
/* 7204:03a9: Sets which buttons the dialog shows, which are pressed or grey, in each mode; the vectoring buttons follow
 * the sub-mode. */
void w2c_setCityDialogLooks(const uint8_t *state, const uint8_t *side, const uint8_t *counts,
    const uint8_t *cities);
/* 7204:0000: Opens or moves the city dialog to the city or site at a map place, drawing it unless it is already shown,
 * and shows the first tutorial help pages; waive=7204:0227 the nearest search never gives -1 here, and the
 * original would read the table before its start. */
void w2c_openCityDialog(int16_t mode, int16_t x, int16_t y, uint8_t *state, const uint8_t *cities,
    const uint8_t *sites, const uint8_t *side, uint8_t *tutorial, const uint8_t *counts, uint8_t *menu_locked);

#endif
