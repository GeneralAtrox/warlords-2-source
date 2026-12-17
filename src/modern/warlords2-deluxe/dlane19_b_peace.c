#include "dlane19_b.h"

/* The 'offer of peace' dialog (0x32) of Deluxe 2.2.4, segment b4af. The handlers sit in overlay segment 4519. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x4519, offset)
#define DATA(offset) FAR(0x4573, offset)

enum { DIALOG = 0x32, AREA = 1, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { SIDE = 0x110, SIDE_RECORDS = 0x191, SIDE_RECORD_SIZE = 20, SIDES = 8 };
enum { OFFER_FLAG = 0x15f, ACCEPTED_FLAG = 0x15b, SIDE_STATE = 0xd0, SIDE_PENDING = 0x137 };
enum { RESIGNATION_TEXT = 0x2d5b, LINES = 0x2d71, LINE2 = 0x2d84, LINE3 = 0x2dad, PEACE_EVENT_TEXT = 0x2dd6 };
enum { REFUSE1 = 0x2dd7, REFUSE2 = 0x2def, REFUSE3 = 0x2e1d, PEACE_EVENT = 7, SETTLE_STATE = 1 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_HELP = 18 };
enum { EVENT_PAD_DOWN = 11, EVENT_PAD_MOVE = 13, KEY_CAPTURE = 0xf1, BUTTON_ACCEPT = 1, BUTTON_REFUSE = 2 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* 2.2.4 b4af:0000: a side whose player is not this machine's only shows that it offers resignation; this
   machine's player gets the dialog. */
void w2d_openPeaceOfferDialog(uint8_t *game, uint8_t *locked)
{
    int16_t side = rd16(game, SIDE);
    uint8_t player = game[(uint16_t)(SIDE_RECORDS + SIDE_RECORD_SIZE * side)];
    int16_t mine = W2D_CALL(w2d_l19_b_commMyNumber)();

    if (player != (uint16_t)mine) {
        W2D_CALL(w2d_l19_b_clearMessage)();
        W2D_CALL(w2d_l19_b_showMessage)(DATA(RESIGNATION_TEXT), 0, side);
        W2D_CALL(w2d_l19_b_fun_bebe)(7);
        W2D_CALL(w2d_l19_b_clearMessage)();
        return;
    }
    W2D_CALL(w2d_l19_b_fun_ae5a)(9);
    wr16(game, OFFER_FLAG, 1);
    *locked = 0;
    W2D_CALL(w2d_l19_b_openDialog)(DIALOG, HANDLER(0x3e), HANDLER(0x43), HANDLER(0x2f), HANDLER(0x34), HANDLER(0x39));
    W2D_CALL(w2d_l19_b_setStrv)(1, DATA(LINES));
    W2D_CALL(w2d_l19_b_setStrv)(2, DATA(LINE2));
    W2D_CALL(w2d_l19_b_setStrv)(3, DATA(LINE3));
    W2D_CALL(w2d_l19_b_setButton)(1, 0);
    W2D_CALL(w2d_l19_b_setButton)(2, 0);
    W2D_CALL(w2d_l19_b_notifyView)();
}

/* 2.2.4 b4af:00de: accepting clears the pending word of every side in state 1, records the event and ends the game
   with the victory screen. */
void w2d_acceptPeaceOffer(uint8_t *game)
{
    int16_t side;
    int16_t i;

    for (i = 0; i < SIDES; i++) {
        uint16_t pending = (uint16_t)(SIDE_PENDING + 2 * i);
        if (rd16(game, pending) != 0 && rd16(game, (uint16_t)(SIDE_STATE + 2 * i)) == SETTLE_STATE)
            wr16(game, pending, 0);
    }
    wr16(game, ACCEPTED_FLAG, 1);
    side = rd16(game, SIDE);
    W2D_CALL(w2d_l19_b_addEvent)(side, PEACE_EVENT, side, 0, DATA(PEACE_EVENT_TEXT));
    W2D_CALL(w2d_l19_b_closeDialog)();
    W2D_CALL(w2d_l19_b_fun_bebe)(7);
    W2D_CALL(w2d_l19_b_showVictory)();
}

/* 2.2.4 b4af:0163: refusing shows the answer on the dialog's own picture, waits for one event, closes. */
void w2d_refusePeaceOffer(const uint8_t *game, uint8_t *locked)
{
    W2D_CALL(w2d_l19_b_fun_ae5a)(10);
    W2D_CALL(w2d_l19_b_disableButton)(BUTTON_ACCEPT);
    W2D_CALL(w2d_l19_b_disableButton)(BUTTON_REFUSE);
    W2D_CALL(w2d_l19_b_enableArea)(AREA);
    *locked = 1;
    W2D_CALL(w2d_l19_b_setStrv)(1, DATA(REFUSE1));
    W2D_CALL(w2d_l19_b_setStrv)(2, DATA(REFUSE2));
    W2D_CALL(w2d_l19_b_setStrv)(3, DATA(REFUSE3));
    W2D_CALL(w2d_l19_b_transScreen)(0xcd, 0, 0, 0x144, 0xc3, 0x1f, 0x34);
    W2D_CALL(w2d_l19_b_transScreen)(0xce, 0, 0, 0x144, 0x5a, 0x1f, 0xf7);
    W2D_CALL(w2d_l19_b_notifyView)();
    W2D_CALL(w2d_l19_b_eventPump)();
    W2D_CALL(w2d_l19_b_closeDialog)();
    W2D_CALL(w2d_l19_b_fun_bebe)(7);
    W2D_CALL(w2d_l19_b_sendSideWord)(rd16(game, SIDE));
    W2D_CALL(w2d_l19_b_endTurnStep)(0);
}

/* 2.2.4 b4af:0218. */
void w2d_peaceOfferLegal(void)
{
    W2D_CALL(w2d_l19_b_refresh)();
}

/* 2.2.4 b4af:0222: a 14-entry jump table at b4af:0292 for event types 5..18. */
int16_t w2d_peaceOfferEvent(const int16_t *event, const uint8_t *locked)
{
    int16_t message = event[EVENT_MESSAGE];

    switch ((uint16_t)(event[EVENT_TYPE] - EVENT_KEY)) {
    case EVENT_KEY - EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l19_b_screenCapture)();
        return *locked != 0;
    case EVENT_BUTTON - EVENT_KEY:
        if (message == BUTTON_ACCEPT)
            W2D_CALL(w2d_l19_b_acceptPeace)();
        else if (message == BUTTON_REFUSE)
            W2D_CALL(w2d_l19_b_refusePeace)();
        return 0;
    case EVENT_PAD_DOWN - EVENT_KEY:
    case EVENT_PAD_DOWN + 1 - EVENT_KEY:
    case EVENT_PAD_MOVE - EVENT_KEY:
        return 1;
    case EVENT_HELP - EVENT_KEY:
        W2D_CALL(w2d_l19_b_viewHelp)(DIALOG, (const uint8_t *)event);
        return 0;
    default:
        return 0;
    }
}

/* 2.2.4 b4af:02ae. */
void w2d_peaceOfferCursor(void)
{
    W2D_CALL(w2d_l19_b_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 b4af:02bb: the shadow once opened, a view notice on phase 16 (a 16-entry jump table at b4af:02e7). */
void w2d_peaceOfferPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l19_b_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l19_b_notifyView)();
}

/* 2.2.4 b4af:0307: the draw handler is empty. */
void w2d_peaceOfferDraw(void)
{
}
