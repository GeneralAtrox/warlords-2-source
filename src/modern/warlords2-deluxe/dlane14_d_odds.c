#include "dlane14_d.h"

/* The odds dialog 0x22 and its five handlers (far pointers through the overlay stubs at 43ac). */
enum { ODDS_DIALOG = 0x22, ODDS_STUBS = 0x43ac, TRIALS = 19, RESULT_WINS = 6, TITLE = 0x7c, HELP_TOPIC = 0x22,
       EVENT_KEY = 5, EVENT_BUTTON = 9, KEY_SCREENSHOT = 0xf1, BUTTON_DONE = 1 };

/* 2.2.4 8360:21e8. Runs the land battle at (x, y) nineteen times without moving anything (8360:1473 with
   mode 0) and returns half the number of runs whose result record (offset 6) is positive. The battle routine
   returns a far pointer to that record, which is the result block. */
int16_t w2d_countBattleWins(int16_t x, int16_t y, const uint8_t *result)
{
    int16_t wins = 0;
    for (int16_t trial = 0; trial < TRIALS; ++trial) {
        W2D_CALL(w2d_l14_dLandBattle)(x, y, 0);
        if (d14_rd16(result, RESULT_WINS) > 0)
            ++wins;
    }
    return (int16_t)(wins / 2);
}

/* 2.2.4 8360:206a. When the odds display is on (3ba8:012c), opens dialog 0x22 with the title (string 0x7c), the
   two labels 0x7d and 0x7e and line 0x7f chosen by the number of wins. */
void w2d_showBattleOdds(int16_t x, int16_t y, const uint8_t *state, const uint8_t *strings,
                        const uint8_t *result)
{
    int16_t file = d14_rd16(strings, 0), wins;
    if (!d14_rd16(state, D14_ODDS_SHOWN))
        return;
    W2D_CALL(w2d_l14_dOpenDialog)(ODDS_DIALOG, D14_FAR(ODDS_STUBS, 0x7f), D14_FAR(ODDS_STUBS, 0x84),
                                  D14_FAR(ODDS_STUBS, 0x70), D14_FAR(ODDS_STUBS, 0x75),
                                  D14_FAR(ODDS_STUBS, 0x7a));
    W2D_CALL(w2d_l14_dSetText)(1, W2D_CALL(w2d_l14_dString)(file, TITLE, 0));
    wins = w2d_countBattleWins(x, y, result);
    W2D_CALL(w2d_l14_dSetText)(2, W2D_CALL(w2d_l14_dString)(file, TITLE + 1, -1));
    W2D_CALL(w2d_l14_dSetText)(3, W2D_CALL(w2d_l14_dString)(file, TITLE + 2, -1));
    W2D_CALL(w2d_l14_dSetText)(4, W2D_CALL(w2d_l14_dString)(file, TITLE + 3, wins));
    W2D_CALL(w2d_l14_dNotifyView)();
}

/* 2.2.4 8360:2197, the dialog's phase handler: command 2 opens help topic 0x22, command 16 notifies the view. */
void w2d_battleOddsPhase(int16_t command)
{
    switch (command) {
    case 2:
        W2D_CALL(w2d_l14_dHelp)(HELP_TOPIC);
        break;
    case 16:
        W2D_CALL(w2d_l14_dNotifyView)();
        break;
    default:
        break;
    }
}

/* 2.2.4 8360:21e3, the dialog's draw handler, which draws nothing. */
void w2d_battleOddsDraw(void)
{
}

/* 2.2.4 8360:2147, the dialog's event handler: key 0xf1 saves a screenshot, button 1 closes the dialog. */
int16_t w2d_battleOddsEvent(const uint8_t *event)
{
    int16_t kind = d14_rd16(event, 0), code = d14_rd16(event, 2);
    if (kind == EVENT_KEY) {
        if (code == KEY_SCREENSHOT)
            W2D_CALL(w2d_l14_dScreenshot)();
    } else if (kind == EVENT_BUTTON && code == BUTTON_DONE) {
        W2D_CALL(w2d_l14_dCloseDialog)();
    }
    return 0;
}

/* 2.2.4 8360:2131, the dialog's legal handler: enables button 1 and refreshes. */
void w2d_battleOddsLegal(void)
{
    W2D_CALL(w2d_l14_dSetButton)(1, 0);
    W2D_CALL(w2d_l14_dRefreshScreen)();
}

/* 2.2.4 8360:218a, the dialog's cursor handler: the arrow cursor. */
void w2d_battleOddsCursor(void)
{
    W2D_CALL(w2d_l14_dSetCursor)(1);
}
