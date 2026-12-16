#include "lane8_a.h"
#include "lane8_a_calls.h"
#include <string.h>

enum { CITY_INDEX = 0, CITY_X = 2, CITY_Y = 4, RAZE_Y = 0, RAZE_X = 2, RAZE_NO_DIALOG = 4, CITY_BYTES = 0x41 };
enum { CONFIRM_TEXT_BYTES = 0x50, RUINS_TEXT_BYTES = 0x34, PENALTY_BASE = 25, PENALTY_DIE = 25 };
enum { DIALOG_AFTER_RAZE = 0, DIALOG_AFTER_CANCEL = 1, RUINS_FLAG = 1, UNUSED_ARGUMENT = 10 };

#define RAZE_FORMAT L8A_DS(0xa6c)   /* "raze %s?" */
#define RAZE_TITLE L8A_DS(0xa75)    /* "Raze City" */
#define RAZE_FIRST L8A_DS(0xa7f)
#define RAZE_SECOND L8A_DS(0xa95)
#define RAZE_FOURTH L8A_DS(0xa9d)   /* "You won't be popular!" */
#define RUINS_FORMAT L8A_DS(0xab3)  /* "%s is in ruins!" */
#define CALL_RAZE_YES 0x300b0025u   /* the overlay entry of 649c:0061 */
#define CALL_RAZE_NO 0x300b002au    /* the overlay entry of 649c:00d3 */

void w2c_confirmRazeOwnedCity(const uint8_t *city, uint8_t *raze, const uint8_t *names, uint8_t *work)
{
    l4_put(raze, RAZE_NO_DIALOG, 0);
    l4_put(raze, RAZE_X, l4_word(city, CITY_X));
    l4_put(raze, RAZE_Y, l4_word(city, CITY_Y));
    W2C_CALL(w2c_l4FormatName)(work, RAZE_FORMAT, names + l4_word(city, CITY_INDEX) * CITY_BYTES);
    W2C_CALL(w2c_l8aMessageBoxLine3)(RAZE_TITLE, RAZE_FIRST, RAZE_SECOND, work, RAZE_FOURTH, CALL_RAZE_YES,
        CALL_RAZE_NO);
    memset(work, 0, CONFIRM_TEXT_BYTES);
}

static void leave_raze(const uint8_t *city, int16_t noDialog, int16_t mode)
{
    if (noDialog)
        W2C_CALL(w2c_l4RunGame)(0, 0);
    else
        W2C_CALL(w2c_cityDialogShowBlocksab4)(mode, l4_word(city, CITY_X), l4_word(city, CITY_Y));
}

void w2c_executeRazeOwnedCity(const uint8_t *city, const uint8_t *raze, const uint8_t *side, uint8_t *scores)
{
    const int16_t penalty = (int16_t)(W2C_CALL(w2c_diceBlocks)(1, PENALTY_DIE, 0) + PENALTY_BASE);
    uint8_t *score = scores + 2 * l4_word(side, 0);
    l4_put(score, 0, l4_word(score, 0) + penalty);
    W2C_CALL(w2c_l8aConvertToRuins)(l4_word(raze, RAZE_X), l4_word(raze, RAZE_Y), UNUSED_ARGUMENT);
    W2C_CALL(w2c_l4CountCities)();
    W2C_CALL(w2c_l4ComputeUpkeep)();
    W2C_CALL(w2c_l4RecalcIncome)();
    leave_raze(city, l4_word(raze, RAZE_NO_DIALOG), DIALOG_AFTER_RAZE);
}

void w2c_cancelRazeOwnedCity(const uint8_t *city, const uint8_t *noDialog)
{
    leave_raze(city, l4_word(noDialog, 0), DIALOG_AFTER_CANCEL);
}

void w2c_convertOwnedCityToRuins(int16_t x, int16_t y, const uint8_t *noDialog, const uint8_t *names,
    uint8_t *work)
{
    const int16_t ruined = W2C_CALL(w2c_l8aMakeCityRuins)(x, y, RUINS_FLAG);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawMap)(1, 1, 0, 0);
    W2C_CALL(w2c_l4MouseShow)();
    if (!l4_word(noDialog, 0))
        return;
    W2C_CALL(w2c_l4FormatName)(work, RUINS_FORMAT, names + ruined * CITY_BYTES);
    W2C_CALL(w2c_oneLineWaitBoxL2b)(work);
    W2C_CALL(w2c_l4DrawTactical)();
    memset(work, 0, RUINS_TEXT_BYTES);
}
