#include "dlane22_a.h"

/* The network version check of Deluxe 2.2.4 (overlay segment 986f, dialog 0x2b; W3 0.10b War3/Verify.cpp). Player 0
   sends its version (message 0x3a) and resends it every 0x5a ticks until every player has answered; each answer
   is compared by major and minor number, and the dialog says whether the game can run. */

#define DS(offset) (0x45730000u | (uint16_t)(offset))
#define HANDLER(offset) (0x44470000u | (uint16_t)(offset))

enum { DIALOG = 0x2b, SEND_VERSION = 0x3a, SEND_OKAY = 0x3c, RESEND = 0x5a };
enum { MY_VERSION = 0x2088, OUR_VERSION = 0x208e, VERSION_FORMAT = 0x2094, THEIR_FORMAT = 0x209d };
enum { THE_GAME = 0x20a6, CAN_RUN = 0x20af, CANNOT_RUN = 0x20b8, PLAYER_FORMAT = 0x20c4, YOU = 0x20d0 };
enum { NOT_YOU = 0x20d7, KEY = 0x20d8 };
enum { PICTURE = 0x3d, ICON_Y = 0x10, ICON_W = 0x20, ICON_H = 0x18, ROW_X = 0xb4, ROW_Y = 0x50, ROW_HEIGHT = 0x19 };
enum { VERSION_STRV = 0xe, PLAYER_STRV = 6, GAME_STRV = 0x16, RUN_STRV = 0x17 };
enum { BUTTON_OKAY = 1, BUTTON_CANCEL = 2, BUTTON_UP = 0, BUTTON_OFF = 2 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, KEY_CAPTURE = 0xf1, CURSOR_POINTER = 1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

static const int16_t icon_x[2] = { 0xb8, 0x78 };

static uint32_t rd32(const uint8_t *block)
{
    return (uint32_t)block[0] | (uint32_t)block[1] << 8 | (uint32_t)block[2] << 16 | (uint32_t)block[3] << 24;
}

static void wr32(uint8_t *block, uint32_t value)
{
    for (int i = 0; i < 4; ++i)
        block[i] = (uint8_t)(value >> 8 * i);
}

/* 2.2.4 986f:0000: opens the dialog; answers whether every version matched when it closes. */
uint8_t w2d_openVerify(uint8_t *deadline, uint8_t *ok, int16_t *count)
{
    W2D_CALL(w2d_l22_a_openDialog)(DIALOG, HANDLER(0x3e), HANDLER(0x43), HANDLER(0x2f), HANDLER(0x34),
        HANDLER(0x39));
    W2D_CALL(w2d_l22_a_drawVerify)();
    *count = 0;
    *ok = 1;
    wr32(deadline, W2D_CALL(w2d_l22_a_timerTicks)() + RESEND);
    if (!W2D_CALL(w2d_l22_a_myNumber)()) {
        W2D_CALL(w2d_l22_a_sendData)(SEND_VERSION, 0, 0);
        W2D_CALL(w2d_l22_a_transScr)(PICTURE, 0x78, ICON_Y, ICON_W, ICON_H, ROW_X, ROW_Y);
        W2D_CALL(w2d_l22_a_setStrv)(VERSION_STRV, DS(MY_VERSION));
    }
    W2D_CALL(w2d_l22_a_notifyView)();
    W2D_CALL(w2d_l22_a_eventPump)();
    return *ok;
}

/* 2.2.4 986f:009b: one player's version has arrived. */
void w2d_msgVergameData(int16_t player, const uint8_t *version, uint8_t *seen, uint8_t *ok, int16_t *count)
{
    int16_t major, minor, patch, their_major, their_minor, their_patch;
    if (seen[player])
        return;
    W2D_CALL(w2d_l22_a_scanMine)(DS(OUR_VERSION), DS(VERSION_FORMAT), &major, &minor, &patch);
    W2D_CALL(w2d_l22_a_scanTheirs)(version, DS(THEIR_FORMAT), &their_major, &their_minor, &their_patch);
    const int same = major == their_major && minor == their_minor;
    ++*count;
    seen[player] = 1;
    *ok = (uint8_t)(*ok && same);
    W2D_CALL(w2d_l22_a_transScr)(PICTURE, icon_x[same], ICON_Y, ICON_W, ICON_H, ROW_X,
        (int16_t)(ROW_Y + ROW_HEIGHT * player));
    W2D_CALL(w2d_l22_a_setStrP)((int16_t)(VERSION_STRV + player), version);
    if (W2D_CALL(w2d_l22_a_playerNumber)() > *count)
        return;
    W2D_CALL(w2d_l22_a_setStrv)(GAME_STRV, DS(THE_GAME));
    W2D_CALL(w2d_l22_a_setStrv)(RUN_STRV, *ok ? DS(CAN_RUN) : DS(CANNOT_RUN));
    if (!W2D_CALL(w2d_l22_a_myNumber)())
        W2D_CALL(w2d_l22_a_setButton)(BUTTON_OKAY, BUTTON_UP);
    W2D_CALL(w2d_l22_a_setButton)(BUTTON_CANCEL, BUTTON_OFF);
    W2D_CALL(w2d_l22_a_refresh)();
}

/* 2.2.4 986f:01c7: the player rows and the key. */
void w2d_drawVerify(uint8_t *text)
{
    for (int16_t player = 0; W2D_CALL(w2d_l22_a_playerNumber)() > player; ++player) {
        const uint32_t you = W2D_CALL(w2d_l22_a_myNumber)() == player ? DS(YOU) : DS(NOT_YOU);
        W2D_CALL(w2d_l22_a_format)(text, DS(PLAYER_FORMAT), (int16_t)(player + 1), you);
        W2D_CALL(w2d_l22_a_setStrP)((int16_t)(PLAYER_STRV + player), text);
    }
    W2D_CALL(w2d_l22_a_shadow)(0x13e, 0x57, 0x1cb, 0x9f, 0x23, 0x28);
    W2D_CALL(w2d_l22_a_setColor)(1);
    W2D_CALL(w2d_l22_a_rect)(0x13f, 0x58, 0x1ca, 0x9e);
    W2D_CALL(w2d_l22_a_shadow)(0x140, 0x59, 0x1c9, 0x9d, 0x28, 0x23);
    W2D_CALL(w2d_l22_a_paintRect)(0x146, 0x51, 0x167, 0x5f);
    W2D_CALL(w2d_l22_a_drawText)(1, 0x14b, 0x51, DS(KEY), 0x7f, 0x23, 0x28, 0x20, 0);
    W2D_CALL(w2d_l22_a_transScr)(PICTURE, 0x78, ICON_Y, ICON_W, ICON_H, 0x145, 0x62);
    W2D_CALL(w2d_l22_a_transScr)(PICTURE, 0xb8, ICON_Y, ICON_W, ICON_H, 0x145, 0x80);
}

/* 2.2.4 986f:02c1: legal buttons: okay not active, cancel up. */
void w2d_verifyLegal(void)
{
    W2D_CALL(w2d_l22_a_setButton)(BUTTON_OKAY, BUTTON_OFF);
    W2D_CALL(w2d_l22_a_setButton)(BUTTON_CANCEL, BUTTON_UP);
    W2D_CALL(w2d_l22_a_refresh)();
}

/* 2.2.4 986f:02e3: the dialog's events; 2 closes it. */
int16_t w2d_verifyEvent(const int16_t *event, uint8_t *ok, const int16_t *count, uint8_t *deadline)
{
    const int16_t message = event[1];
    if (event[0] == EVENT_KEY) {
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l22_a_capture)();
    } else if (event[0] == EVENT_BUTTON) {
        if (message == BUTTON_OKAY) {
            W2D_CALL(w2d_l22_a_sendData)(SEND_OKAY, 0, 0);
            W2D_CALL(w2d_l22_a_pollEvents)();
            return 2;
        }
        if (message == BUTTON_CANCEL) {
            *ok = 0;
            return 2;
        }
    }
    if (W2D_CALL(w2d_l22_a_playerNumber)() > *count) {
        const int32_t now = (int32_t)W2D_CALL(w2d_l22_a_timerTicks)();
        if (now >= (int32_t)rd32(deadline)) {
            W2D_CALL(w2d_l22_a_sendData)(SEND_VERSION, 0, 0);
            wr32(deadline, rd32(deadline) + RESEND);
        }
    }
    return 0;
}

/* 2.2.4 986f:0376: the pointer. */
void w2d_verifyCursor(void)
{
    W2D_CALL(w2d_l22_a_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 986f:0383: the dialog's shadow once opened, a view notice when on top again. */
void w2d_verifyPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l22_a_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l22_a_notifyView)();
}

/* 2.2.4 986f:03cf: the draw handler does nothing. */
void w2d_verifyDraw(void)
{
}
