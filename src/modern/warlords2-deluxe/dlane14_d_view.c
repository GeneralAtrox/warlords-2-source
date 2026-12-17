#include "dlane14_d.h"

/* The nine 360x40 strips the map display paints into, from picture 0x92 down. */
enum { ROW_PICTURE = 0x92, ROWS = 9, TILE = 40, ROW_WIDTH = 360, BOARD_LEFT = 16, BOARD_TOP = 30,
       MARKER = 0xba, MESSAGE_WAIT = 5 };

/* 2.2.4 8360:1950. A battle message is shown, with a wait of 5, only while messages are enabled (ds:0x1b52). */
void w2d_showBattleMessage(const uint8_t *text, const uint8_t *enabled, const uint8_t *state)
{
    if (*enabled)
        W2D_CALL(w2d_l14_dMessage)(text, MESSAGE_WAIT, d14_rd16(state, D14_SIDE));
}

/* Centre the map on the saved focus (3ba8:017d/017f), redraw it and copy the nine row strips to the screen. */
static void show_board(const uint8_t *state)
{
    W2D_CALL(w2d_l14_dCentreMap)(d14_rd16(state, D14_CENTRE_X), d14_rd16(state, D14_CENTRE_Y));
    W2D_CALL(w2d_l14_dRedrawMap)();
    for (int16_t row = 0; row < ROWS; ++row)
        W2D_CALL(w2d_l14_dBlitScreen)((int16_t)(ROW_PICTURE + row), 0, 0, ROW_WIDTH, TILE, BOARD_LEFT,
                                      (int16_t)(row * TILE + BOARD_TOP));
}

/* 2.2.4 8360:1a7e. With more than one human side in a hidden game, a side at level 1 sees nothing. In a hidden
   network or observed game the board is only shown when the square (x, y) has been seen (bit 7 of the
   112-wide map at segment 297d). */
void w2d_showBattleView(int16_t x, int16_t y, const uint8_t *state, const uint8_t *network,
                        const uint8_t *observer, const uint8_t *seen)
{
    int16_t humans = 0, side = d14_rd16(state, D14_SIDE);
    int hidden = d14_rd16(state, D14_HIDDEN) != 0;
    for (int16_t i = 0; i < 8; ++i)
        if (d14_rd16(state, D14_ACTIVE + 2u * (uint32_t)i) && !d14_rd16(state, D14_LEVELS + 2u * (uint32_t)i))
            ++humans;
    if (humans > 1 && hidden && d14_rd16(state, D14_LEVELS + 2u * (uint32_t)side) == 1)
        return;
    if (hidden && (*network || *observer) && !(seen[(uint32_t)(y * D14_MAP_WIDTH + x)] & 0x80))
        return;
    show_board(state);
}

/* 2.2.4 8360:1b89. Shows the board and draws the battle marker (picture 0xba) over the square (x, y), relative
   to the view origin 3ba8:0177/0175. */
void w2d_markBattleSquare(int16_t x, int16_t y, const uint8_t *state)
{
    show_board(state);
    W2D_CALL(w2d_l14_dTransScreen)(MARKER, 0, 0, TILE, TILE,
                                   (int16_t)((x - d14_rd16(state, D14_VIEW_X)) * TILE + BOARD_LEFT),
                                   (int16_t)((y - d14_rd16(state, D14_VIEW_Y)) * TILE + BOARD_TOP));
}

/* 2.2.4 8360:2421. Refreshes the view with no map, panel or status redraw. */
void w2d_refreshAfterBattle(void)
{
    W2D_CALL(w2d_l14_dRefresh)(0, 0, 0);
}
