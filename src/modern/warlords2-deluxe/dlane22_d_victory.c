#include "dlane22_d.h"

/* The plain victory dialog (0x33) of Deluxe 2.2.4, segment baea: baea:0000 opens it when VICTORY.FLI is missing.
   The handlers sit in overlay segment 4551. */

enum { DIALOG = 0x33, AREA = 1, CURSOR_POINTER = 1, PHASE_OPENED = 2 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_RELEASE = 12, KEY_CAPTURE = 0xf1 };
enum { FLAG_A = 0x157, FLAG_B = 0x15b, FLAG_C = 0x15d, FLAG_D = 0x15f, HIDDEN = 0x124, READY_VICTORY = 5 };

static void wr16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The ending baea:041f shares with baea:0000 (baea:03ad): wait for every player, set the four game flags, clear the
   fog cache and the hidden word, redraw and go on with the turn. */
static void finish_victory(uint8_t *game)
{
    W2D_CALL(w2d_l22_d_waitForPlayers)(READY_VICTORY);
    wr16(game, FLAG_B, 1);
    wr16(game, FLAG_A, 1);
    wr16(game, FLAG_C, 1);
    wr16(game, FLAG_D, 1);
    W2D_CALL(w2d_l22_d_clearFogTiles)();
    wr16(game, HIDDEN, 0);
    W2D_CALL(w2d_l22_d_redrawMain)(1, 1, 1);
    W2D_CALL(w2d_l22_d_continueSideTurn)(0);
}

/* 2.2.4 baea:041f: key 0xf1 saves the screen; any other key, or a release, closes the dialog and ends the victory. */
int16_t w2d_victorySequenceEvent(const int16_t *event, uint8_t *game)
{
    int16_t type = event[EVENT_TYPE];

    if (type == EVENT_KEY && event[EVENT_MESSAGE] == KEY_CAPTURE) {
        W2D_CALL(w2d_l22_d_screenCapture)();
    } else if (type == EVENT_KEY || type == EVENT_RELEASE) {
        W2D_CALL(w2d_l22_d_closeDialog)();
        finish_victory(game);
    }
    return 0;
}

/* 2.2.4 baea:0412. */
void w2d_victorySequenceLegal(void)
{
    W2D_CALL(w2d_l22_d_enableArea)(AREA);
}

/* 2.2.4 baea:04bb. */
void w2d_victorySequenceCursor(void)
{
    W2D_CALL(w2d_l22_d_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 baea:04c8: the shadow once opened (a 16-entry jump table at baea:04ef; the other arms are empty). */
void w2d_victorySequencePrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l22_d_dropShadow)(DIALOG);
}

/* 2.2.4 baea:050f: the draw handler is empty. */
void w2d_victorySequenceDraw(void)
{
}
