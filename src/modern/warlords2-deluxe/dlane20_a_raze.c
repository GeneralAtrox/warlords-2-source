#include "dlane20_a.h"

/* Razing an own city from the city dialog (Deluxe 2.2.4, segment a3fc). The game state is segment 3ba8: the side
   to move at +0x110, a word per side at +0x10e3 that a raze adds to, and the 65-byte city records at +0x157d
   (x +0, y +2, name +4). A set ds:0x37e2 means nothing is drawn. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define DATA(offset) FAR(0x4573, offset)
#define GAME_FAR(offset) FAR(0x3ba8, offset)

enum {
    SIDE_TO_MOVE = 0x110, RAZE_WORDS = 0x10e3, CITIES = 0x157d, CITY_SIZE = 0x41, CITY_NAME = 4,
    RAZE_FORMAT = 0x2642, RAZE_TITLE = 0x264b, RAZE_LINE1 = 0x2655, RAZE_LINE2 = 0x266b, RAZE_WARNING = 0x2673
};

/* 2.2.4 a3fc:0000: the city dialog's Raze button. Asks "Raze City / Are you sure that you / want to / raze <city>? /
   You won't be popular!"; yes sends the raze (command 0x20, side and city) and turns the dialog to information. */
void w2d_confirmRazeCity(const int16_t *city, const uint8_t *game, uint8_t *text)
{
    uint16_t name = (uint16_t)(CITIES + CITY_NAME + (int16_t)(*city * CITY_SIZE));
    W2D_CALL(w2d_l20_a_format)(text, DATA(RAZE_FORMAT), GAME_FAR(name));
    if (W2D_CALL(w2d_l20_a_confirm)(DATA(RAZE_TITLE), DATA(RAZE_LINE1), DATA(RAZE_LINE2), text, DATA(RAZE_WARNING))) {
        W2D_CALL(w2d_l20_a_sendRaze)(l20a_rd16(game, SIDE_TO_MOVE), *city);
        W2D_CALL(w2d_l20_a_infoMode)();
    }
}

/* 2.2.4 a3fc:0062: the receiver of command 0x20. Adds the amount to the side's word, razes the city's square,
   recounts the cities, upkeep and income, and redraws the map unless drawing is off. */
void w2d_msgRazeOwnCity(int16_t side, int16_t city, int16_t amount, uint8_t *game, const int16_t *quiet)
{
    int32_t word = RAZE_WORDS + (int16_t)(side * 2);
    l20a_wr16(game, word, (int16_t)(l20a_rd16(game, word) + amount));
    int32_t record = CITIES + (int16_t)(city * CITY_SIZE);
    W2D_CALL(w2d_l20_a_razeRedraw)(l20a_rd16(game, record), l20a_rd16(game, record + 2));
    W2D_CALL(w2d_l20_a_countCities)();
    W2D_CALL(w2d_l20_a_refreshCities)();
    W2D_CALL(w2d_l20_a_treasury)();
    if (*quiet == 0)
        W2D_CALL(w2d_l20_a_redrawMap)();
}

/* 2.2.4 a3fc:00bf: razes the square (a3fc:00e9) and redraws the strategic map unless drawing is off. */
void w2d_razeCityAndRedrawMap(int16_t x, int16_t y, const int16_t *quiet)
{
    W2D_CALL(w2d_l20_a_razeMap)(x, y);
    if (*quiet == 0)
        W2D_CALL(w2d_l20_a_strategicMap)(1, 1, 0, 0);
}
