#include "dlane20_c.h"

/* The handlers of the quest dialog (0x1a; overlay stubs 4487:0039 event, 003e legal, 0043 cursor, 0048 pre/post,
   004d draw) and the quest enemy test of Deluxe 2.2.4. */

enum { BUTTON_CLOSE = 1, BUTTON_UP = 0, CURSOR_POINTER = 1, PHASE_ON_TOP = 16 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_BUTTON = 9, KEY_CAPTURE = 0xf1, PICKED = 2 };
enum { DIPLOMACY = 0x11c, SIDE_TO_MOVE = 0x110, HUMANS_HATED = 0x116, LEVELS = 0xd0, RELATIONS = 0x153b };
enum { NEUTRAL = 15, SIDES = 8, MOST_HATED = 7, WAR = 2 };

/* 2.2.4 9fbe:0b84: the close button up, then a refresh. */
void w2d_questDialogLegal(void)
{
    W2D_CALL(w2d_l20_c_setButton)(BUTTON_CLOSE, BUTTON_UP);
    W2D_CALL(w2d_l20_c_refresh)();
}

/* 2.2.4 9fbe:0b9a: the capture key saves the screen; the close button, when the dialog was opened for a newly
   given quest (ds:0x9816), hands over to 9fbe:0x199b and answers 2, else closes and redraws the map panel. */
int16_t w2d_questDialogEvent(const int16_t *event, const uint8_t *picking)
{
    const int16_t message = event[EVENT_MESSAGE];
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l20_c_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (message != BUTTON_CLOSE)
            break;
        if (*picking) {
            W2D_CALL(w2d_l20_c_questClose)();
            return PICKED;
        }
        W2D_CALL(w2d_l20_c_closeDialog)();
        W2D_CALL(w2d_l20_c_mapPanel)(1, 1, 1);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 9fbe:0bfe. */
void w2d_questDialogCursor(void)
{
    W2D_CALL(w2d_l20_c_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 9fbe:0c0b: only phase 16 does anything, a view notice (16-entry jump table at 9fbe:0c2f). */
void w2d_questDialogPrePost(int16_t phase)
{
    if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l20_c_notifyView)();
}

/* 2.2.4 9fbe:0c4f: the draw handler is empty. */
void w2d_questDialogDraw(void)
{
}

/* 2.2.4 9fbe:0c54: 1 when a quest may be set against the side: diplomacy is off, the side is the neutrals, the
   reputation order (7d9b:0a42) puts it in the last slot, the side to move is at war with it, or the game word
   3ba8:0x116 is set and the side is human (level word 0). count, order and slots are the original's frame words it fills. */
int16_t w2d_isQuestEnemySide(int16_t side, const uint8_t *game, uint8_t *count, uint8_t *order, uint8_t *slots)
{
    if (!l20c_rd16(game, DIPLOMACY) || side == NEUTRAL)
        return 1;
    W2D_CALL(w2d_l20_c_arrange)(count, order, slots);
    for (int16_t i = 0; i < l20c_rd16(count, 0); ++i) {
        if (l20c_rd16(order, (uint16_t)(2 * i)) == side && l20c_rd16(slots, (uint16_t)(2 * i)) == MOST_HATED)
            return 1;
    }
    const uint16_t relation = (uint16_t)(RELATIONS + (uint16_t)(l20c_rd16(game, SIDE_TO_MOVE) * SIDES + side));
    if ((game[relation] & 3) == WAR)
        return 1;
    if (l20c_rd16(game, HUMANS_HATED) && !l20c_rd16(game, (uint16_t)(LEVELS + 2 * side)))
        return 1;
    return 0;
}
