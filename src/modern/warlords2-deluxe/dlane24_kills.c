#include "dlane24.h"

/* The kills report of Deluxe 2.2.4 (segment b743, dialog 0x24): how many armies, allies, heroes and ships of the
   chosen side (ds:0x9bfe) the side at this machine has destroyed. */

enum { DIALOG = 0x24, BUTTON_DONE = 1, BUTTON_SIDE0 = 2, KINDS = 4 };
enum { TYPE_COUNT = 0x1d, TYPE_SIZE = 6, TYPE_ARMY = 0xb, TYPE_ALLY = 0x19, TYPE_HERO = 0x1c, TYPE_SHIP = 5 };
enum { KILLS = 0x1163, KILLS_VIEWER = 0x50, KILLS_SIDE = 0xa, SIDE_STATE = 0xc0, SIDE_ABSENT = 3 };
enum { TEXT_TITLE = 0x51, TEXT_OWN = 0x52, TEXT_OTHER = 0x57, PICTURE_X = 0x2c, PICTURE_Y = 0x80, ROW = 0x23 };

/* 2.2.4 b743:0000: opens the kills report on the side to move. */
void w2d_openKillReport(int16_t *side, const uint8_t *game)
{
    *side = l24_rd16(game, L24_SIDE);
    W2D_CALL(w2d_l24_drawKills)();
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 b743:001b: draws the report, opening the dialog first when none is open: four pictures (the first army
   type, the last allied type by the flag in ds:0x8164's 6-byte records, a hero, a ship) and a line for each. */
void w2d_drawKillReport(const int16_t *viewer, const int16_t *side, const int16_t *quiet, const uint8_t *types,
    const int16_t *strings, const uint8_t *game, uint8_t *line, uint32_t line_far)
{
    int16_t army = TYPE_ARMY, ally = TYPE_ALLY;
    if (*quiet == 0) {
        W2D_CALL(w2d_l24_openDialog)(DIALOG, L24_FAR(0x452d, 0x2f), L24_FAR(0x452d, 0x34), L24_FAR(0x452d, 0x20),
            L24_FAR(0x452d, 0x25), L24_FAR(0x452d, 0x2a));
        W2D_CALL(w2d_l24_setStrv)(1, W2D_CALL(w2d_l24_stringText)(*strings, TEXT_TITLE, 0));
    }
    for (int16_t type = 0; type < TYPE_COUNT; ++type) {
        if (types[type * TYPE_SIZE] == 0) {
            army = type;
            break;
        }
    }
    for (int16_t type = TYPE_ALLY; type >= 0; --type) {
        if (types[type * TYPE_SIZE]) {
            ally = type;
            break;
        }
    }
    W2D_CALL(w2d_l24_paintRect)(PICTURE_X, PICTURE_Y, 0x50, 0x12c);
    const int16_t pictures[KINDS] = { army, ally, TYPE_HERO, TYPE_SHIP };
    for (int16_t kind = 0; kind < KINDS; ++kind)
        W2D_CALL(w2d_l24_drawArmy)(pictures[kind], *side, 0, PICTURE_X, (int16_t)(PICTURE_Y + ROW * kind), 0, 0, 0,
            0, 1, 0, 0);
    const int16_t text = *side == *viewer ? TEXT_OWN : TEXT_OTHER;
    for (int16_t kind = 0; kind < KINDS; ++kind) {
        const int16_t kills = l24_rd16(game,
            (uint16_t)(*viewer * KILLS_VIEWER + *side * KILLS_SIDE + 2 * kind) + KILLS);
        uint32_t shown = L24_DATA(0x2f6c);
        if (kills > 0) {
            const uint32_t format = W2D_CALL(w2d_l24_stringText)(*strings, (int16_t)(text + kind), kills != 1);
            W2D_CALL(w2d_l24_format)(line, format, kills);
            shown = line_far;
        }
        W2D_CALL(w2d_l24_setStrv)((int16_t)(kind + 2), shown);
    }
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 b743:0220: shows another side's kills. */
void w2d_pickKillReportSide(int16_t choice, int16_t *side)
{
    *side = choice;
    W2D_CALL(w2d_l24_drawKills)();
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 b743:0234: the Done button. */
void w2d_closeKillReport(void)
{
    W2D_CALL(w2d_l24_closeDialog)();
    W2D_CALL(w2d_l24_refreshMain)(0, 0, 0);
}

/* 2.2.4 b743:024c: the side buttons: lit for the side shown, grey for a side not in the game. */
void w2d_killReportLegal(const int16_t *side, const uint8_t *game)
{
    for (int16_t i = 0; i < L24_SIDES; ++i) {
        int16_t state = L24_BUTTON_UP;
        if (i == *side)
            state = L24_BUTTON_LIT;
        else if (l24_rd16(game, SIDE_STATE + 2 * i) == SIDE_ABSENT)
            state = L24_BUTTON_OFF;
        W2D_CALL(w2d_l24_setButton)((int16_t)(BUTTON_SIDE0 + i), state);
    }
    W2D_CALL(w2d_l24_setButton)(BUTTON_DONE, L24_BUTTON_UP);
    W2D_CALL(w2d_l24_refresh)();
}

/* 2.2.4 b743:02a0: the kills report's events (with the arms Ghidra split off at 02cf and 02ff). */
int16_t w2d_killReportEvent(const int16_t *event)
{
    if (event[0] == L24_EVENT_KEY) {
        if (event[1] == L24_KEY_CAPTURE)
            W2D_CALL(w2d_l24_capture)();
    } else if (event[0] == L24_EVENT_BUTTON) {
        if (event[1] == BUTTON_DONE)
            W2D_CALL(w2d_l24_closeKills)();
        else
            W2D_CALL(w2d_l24_pickKills)((int16_t)(event[1] - BUTTON_SIDE0));
    } else if (event[0] == L24_EVENT_HELP) {
        W2D_CALL(w2d_l24_viewHelp)(DIALOG, (const uint8_t *)event);
    }
    return 0;
}
