#include "dlane22_c.h"

/* Dialog 0x28 of Deluxe 2.2.4, the network game check (segment b9e0): its drawing, the host's accept and cancel,
   and the handlers reached through the overlay stubs 554a:0048 (event 0fd3), 004d (legal 0fb1), 0052 (cursor
   1030), 0057 (pre/post 103d) and 005c (draw 1089). */

enum { TILES = 0x2c, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, KEY_CAPTURE = 0xf1, BUTTON_ACCEPT = 1, BUTTON_CANCEL = 2 };
enum { TEXT_TITLE = 1, TEXT_SAVE = 2, TEXT_SETS = 4, TEXT_PLAYERS = 8 };

/* 2.2.4 b9e0:0c44: cancel (message 0x38) closes the dialog. */
void w2d_cancelNetworkScenarioCheck(void)
{
    W2D_CALL(w2d_l22_c_closeDialog)();
}

/* 2.2.4 b9e0:0c4e: accept (message 0x39) closes the dialog; the host sends the saved game's or the scenario's
   name, with its NUL. `save` is the saved-game flag ds:0x9c1a, `record` the record ds:0x9c1c. */
void w2d_acceptNetworkScenarioCheck(const uint8_t *save, const uint8_t *record)
{
    W2D_CALL(w2d_l22_c_closeDialog)();
    if (W2D_CALL(w2d_l22_c_myNumber)() != 0)
        return;
    const uint8_t *name = *save ? record + L22C_SAVE_NAME : record + L22C_SCENARIO_NAME;
    uint16_t length = 0;
    while (name[length] != 0)
        ++length;
    W2D_CALL(w2d_l22_c_sendData)(*save ? L22C_SEND_SAVE : L22C_SEND_SCENARIO, name, (uint16_t)(length + 1));
}

/* One tile of the column headers (tile sheet 0x2c, 24 by 24 at (x, y) of the sheet, drawn at (to_x, to_y)). */
static void header_tile(int16_t x, int16_t to_x, int16_t to_y)
{
    W2D_CALL(w2d_l22_c_blit)(TILES, x, 0x20, 0x18, 0x18, to_x, to_y);
}

/* 2.2.4 b9e0:0c9a: draws the dialog. `save` is the saved-game flag ds:0x9c1a, `text` the line buffer ds:0x99ee.
   Ghidra's body stops at 0cba; the function runs to its RETF at 0fb0. */
void w2d_drawNetworkScenarioCheck(const uint8_t *save, uint8_t *text)
{
    static const int16_t columns[2][4] = {{0xa8, 0xda, 0x10c, 0x13e}, {0xc6, 0xee, 0x116, 0x13e}};
    static const int16_t sheet[4] = {0x18, 0x30, 0x48, 0x60};
    const int saved = *save != 0;

    W2D_CALL(w2d_l22_c_setStrv)(TEXT_TITLE, saved ? L22C_DATA(0x319a) : L22C_DATA(0x31ae));
    if (saved)
        header_tile(0xed, 0x1a, 0x32);
    header_tile(0, saved ? 0xb9 : 0x1a, 0x32);
    header_tile(0x18, 0x158, 0x32);
    header_tile(0x30, 0x1a, 0x4d);
    header_tile(0x48, 0xb9, 0x4d);
    header_tile(0x60, 0x158, 0x4d);
    if (saved)
        header_tile(0xed, 0x76, 0x96);
    header_tile(0, saved ? 0x9e : 0x76, 0x96);
    for (int k = 0; k < 4; ++k)
        header_tile(sheet[k], columns[saved][k], 0x96);

    if (saved)
        W2D_CALL(w2d_l22_c_setStrv)(TEXT_SAVE, L22C_DATA(L22C_RECORD_DS + L22C_SAVE_NAME));
    W2D_CALL(w2d_l22_c_setStrv)(saved ? 3 : 2, L22C_DATA(L22C_RECORD_DS + L22C_SCENARIO_TITLE));
    for (int16_t k = 0; k < 4; ++k)
        W2D_CALL(w2d_l22_c_setStrv)((int16_t)(TEXT_SETS + k),
                                    L22C_DATA(L22C_RECORD_DS + L22C_ARMY_SET + L22C_SET_TITLE + 0x22 * k));
    for (int16_t k = 0; k < W2D_CALL(w2d_l22_c_playerCount)(); ++k) {
        uint32_t you = W2D_CALL(w2d_l22_c_myNumber)() == k ? L22C_DATA(0x31cd) : L22C_DATA(0x31d4);
        W2D_CALL(w2d_l22_c_formatPlayer)(text, L22C_DATA(0x31c1), (int16_t)(k + 1), you);
        W2D_CALL(w2d_l22_c_setStrv)((int16_t)(TEXT_PLAYERS + k), L22C_DATA(0x99ee));
    }

    W2D_CALL(w2d_l22_c_shadow)(0x166, 0xb7, 0x1f3, 0x122, 0x23, 0x28);
    W2D_CALL(w2d_l22_c_setColor)(1);
    W2D_CALL(w2d_l22_c_rect)(0x167, 0xb8, 0x1f2, 0x121);
    W2D_CALL(w2d_l22_c_shadow)(0x168, 0xb9, 0x1f1, 0x120, 0x28, 0x23);
    W2D_CALL(w2d_l22_c_paintRect)(0x16e, 0xb1, 0x18f, 0xbf);
    W2D_CALL(w2d_l22_c_drawText)(1, 0x173, 0xb1, L22C_DATA(0x31d5), 0x7f, 0x23, 0x28, 0x20, 0);
    for (int16_t k = 0; k < 3; ++k)
        W2D_CALL(w2d_l22_c_trans)(TILES, (int16_t)(0x78 + 0x20 * k), 0x20, 0x20, 0x18, 0x16d,
                                  (int16_t)(0xc2 + 0x1e * k));
}

/* 2.2.4 b9e0:0fb1: the legal handler: both buttons down until every player answered. */
void w2d_networkCheckLegal(void)
{
    W2D_CALL(w2d_l22_c_setButton)(1, 2);
    W2D_CALL(w2d_l22_c_setButton)(2, 2);
    W2D_CALL(w2d_l22_c_refresh)();
}

/* 2.2.4 b9e0:0fd3: the event handler. Event words: type, message. */
int16_t w2d_networkCheckEvent(const int16_t *event)
{
    switch (event[0]) {
    case EVENT_KEY:
        if (event[1] == KEY_CAPTURE)
            W2D_CALL(w2d_l22_c_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (event[1] == BUTTON_ACCEPT)
            W2D_CALL(w2d_l22_c_sendEmpty)(L22C_SEND_ACCEPT, 0, 0);
        else if (event[1] == BUTTON_CANCEL)
            W2D_CALL(w2d_l22_c_sendEmpty)(L22C_SEND_CANCEL, 0, 0);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 b9e0:1030: the cursor handler, the pointer. */
void w2d_networkCheckCursor(void)
{
    W2D_CALL(w2d_l22_c_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 b9e0:103d: the pre/post handler (16-word jump table at b9e0:1069; phases 1, 4 and 8 do nothing). */
void w2d_networkCheckPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l22_c_dropShadow)(L22C_DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l22_c_notifyView)();
}

/* 2.2.4 b9e0:1089: the draw handler is empty. */
void w2d_networkCheckDraw(void)
{
}
