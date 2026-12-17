#ifndef W2D_DLANE3_DRAW_LOCAL_H
#define W2D_DLANE3_DRAW_LOCAL_H

#include "dlane3_calls.h"

/* What the city dialog draws from; see dlane3_draw.h. */
typedef struct {
    const uint8_t *dialog, *state, *tiles, *armies, *files, *abilities, *ability_rects;
    const uint8_t *city;   /* the record of the city it shows */
    int16_t shown, me;     /* its number, and the side that looks */
    uint8_t *line, *other; /* room for two texts of 50 bytes, and three more of 40 */
} CityView;

enum { CITY = 0x157d, CITY_SIZE = 65, OWNER = 21, MAKES = 44, TURNS_LEFT = 45, LINE = 50, OTHER = 120 };

/* A city's four slots for types it can make: the types, then their figures. */
enum { SLOT_TYPE = 22, SLOT_TIME = 26, SLOT_STRENGTH = 30, SLOT_MOVES = 34, SLOT_COST = 38 };

uint32_t w2d_cityDialogString(const CityView *v, int16_t group, int16_t line);
void w2d_cityDialogCapital(const CityView *v, int16_t x, int16_t y);
void w2d_cityDialogArmy(int16_t type, int16_t side, int16_t x, int16_t y);
void w2d_drawCityProduction(const CityView *v);
void w2d_drawCityVectoring(const CityView *v);

#endif
