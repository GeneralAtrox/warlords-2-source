#include "dlane9_local.h"

#define COMBAT_HANDLER(offset) L9_FAR(0x43b5, offset)
enum { DIALOG_COMBAT = 0x21, CURSOR_HOURGLASS = 14 };
enum { DEFENDERS = 32, PLACES = 40, ROW = 8 };    /* attackers stand at 0 to 31 in four rows, defenders after them */
/* The battle's block at ds:0x830c. An array of the attackers' is followed by the eight defenders'. */
enum {
    LOSS_COUNT = 0, LOSSES = 1, DEFENDER_SIDE = 0x46, ATTACKER_SIDE = 0x47, MARKED = 0x50, MARKED_DEFENDERS = 0x28,
    VARIANT = 0xa0, VARIANT_DEFENDERS = 0x78, UNITS = 0xc8, UNITS_DEFENDERS = 0xa0,
    DEFENDER_COUNT = 0x138, ATTACKER_COUNT = 0x139
};
enum { GUARD_COUNT = 0x14, GUARD_SIDE = 8 };
enum { GRID_ROWS = 0, GRID_EVEN = 5, GRID_ODD = 13 };

void w2d_openCombat(const uint8_t *battle, int16_t *messageY)
{
    W2D_CALL(w2d_l9_openDialog)(DIALOG_COMBAT, COMBAT_HANDLER(0x34), COMBAT_HANDLER(0x39), COMBAT_HANDLER(0x25),
        COMBAT_HANDLER(0x2a), COMBAT_HANDLER(0x2f));
    *messageY = 0xdc;
    W2D_CALL(w2d_l9_drawShield)((int8_t)battle[ATTACKER_SIDE], 5, 0, 0x5a, 0x38);
    W2D_CALL(w2d_l9_drawShield)((int8_t)battle[DEFENDER_SIDE], 5, 0, 0x5a, 0x115);
    W2D_CALL(w2d_l9_playCombat)();
    W2D_CALL(w2d_l9_flushEvents)();
}

void w2d_combatLegal(void)
{
    W2D_CALL(w2d_l9_enableArea)(1);
    W2D_CALL(w2d_l9_refresh)();
}

/* Any key or click but the one that saves the screen ends the wait. */
int16_t w2d_combatEvent(const int16_t *event)
{
    const int16_t type = event[EVENT_TYPE];
    if (type == EVENT_KEY) {
        if (event[EVENT_MESSAGE] != KEY_CAPTURE) return 1;
        W2D_CALL(w2d_l9_screenCapture)();
        return 0;
    }
    return type >= EVENT_PAD_DOWN && type <= EVENT_PAD_MOVE;
}

void w2d_combatCursor(void)
{
    W2D_CALL(w2d_l9_setCursor)(CURSOR_POINTER);
}

void w2d_combatPrePost(int16_t phase)
{
    if (phase == PHASE_ON_TOP) W2D_CALL(w2d_l9_notifyView)();
}

void w2d_combatDraw(void)
{
}

/* Writes one line of the battle's result under the last one. */
void w2d_drawCombatMessage(uint32_t text, int16_t *messageY)
{
    W2D_CALL(w2d_l9_drawText)(SMALL_FONT, 0xe8, *messageY, text, 0xff, 1, 1, 1, 1);
    *messageY += 20;
}

/* Waits for a person whose turn it is, then closes the battle. */
void w2d_endCombat(const int16_t *side, const int16_t *levels, const uint8_t *paced, uint8_t *redraw)
{
    if (levels[*side] == 0) {
        W2D_CALL(w2d_l9_notifyView)();
        W2D_CALL(w2d_l9_eventPump)();
        W2D_CALL(w2d_l9_setCursor)(CURSOR_HOURGLASS);
    }
    W2D_CALL(w2d_l9_stopEffects)(1);
    if (*paced) W2D_CALL(w2d_l9_wait)(9);
    *redraw = 1;
    W2D_CALL(w2d_l9_closeDialog)();
}

/* Flashes the casualty mark over the army at x, y, then takes the army off. */
void w2d_drawCombatAnimation(int16_t x, int16_t y, uint8_t pause)
{
    W2D_CALL(w2d_l9_sprite)(0xba, 0x29, 0, 0x1c, 0x19, (int16_t)(x + 2), (int16_t)(y + 2));
    if (pause) W2D_CALL(w2d_l9_waitOrEvent)(10);
    else W2D_CALL(w2d_l9_wait)(3);
    W2D_CALL(w2d_l9_restoreArea)(x, y, (int16_t)(x + 0x1f), (int16_t)(y + 0x1d));
}

/* Takes the fallen off in order: 1 is a defender, anything else an attacker. x and y are the places of
 * w2d_drawCombatLines. The original meant the first key to speed this up, but asks for the next key before each
 * loss and counts "no key" as one, so only the screen-saving key keeps the slow pace. */
void w2d_drawCombatLosses(const uint8_t *battle, const int16_t *x, const int16_t *y, int16_t *left, int16_t *right)
{
    int16_t attacker = 0, defender = 0;
    uint8_t slow = 1;
    for (int16_t i = 0; i < (int8_t)battle[LOSS_COUNT]; i++) {
        if (W2D_CALL(w2d_l9_getKey)() == KEY_CAPTURE) W2D_CALL(w2d_l9_screenCapture)();
        else slow = 0;
        if (slow) {
            W2D_CALL(w2d_l9_mouseButtons)(left, right);
            if (*left || *right) slow = 0;
        }
        W2D_CALL(w2d_l9_pollEvents)();
        const int defends = battle[LOSSES + i] == 1;
        const int16_t at = (int16_t)(defends ? DEFENDERS + defender++ : attacker++);
        if (slow) W2D_CALL(w2d_l9_playEffect)(!defends);
        W2D_CALL(w2d_l9_combatAnimation)(x[at], y[at], slow);
        if (slow) slow = !W2D_CALL(w2d_l9_waitOrEvent)(6);
        if (slow) slow = !W2D_CALL(w2d_l9_waitOrEvent)(10);
        else W2D_CALL(w2d_l9_wait)(6);
        W2D_CALL(w2d_l9_pollEvents)();
    }
    W2D_CALL(w2d_l9_flushEvents)();
}

/* Centres up to eight armies in the row of place `first`. Odd numbers stand on the odd columns. */
static void place_row(int16_t first, int16_t count, const int16_t *grid, int16_t *x, int16_t *y)
{
    const int16_t *columns = grid + (count % 2 ? GRID_ODD : GRID_EVEN) + 4 - (count + 1) / 2;
    for (int16_t i = 0; i < count; i++) {
        x[first + i] = columns[i];
        y[first + i] = grid[GRID_ROWS + first / ROW];
    }
}

static void draw_army(const uint8_t *battle, int16_t place, int16_t x, int16_t y)
{
    const int defends = place >= DEFENDERS;
    if (battle[(defends ? MARKED_DEFENDERS : MARKED) + place])
        W2D_CALL(w2d_l9_sprite)(0x8d, 0x1b8, 0x1f, 0x20, 9, (int16_t)(x + 2), (int16_t)(y + 0x13));
    int16_t unit = (int8_t)battle[(defends ? UNITS_DEFENDERS : UNITS) + place];
    if (unit == HERO_UNIT && battle[(defends ? VARIANT_DEFENDERS : VARIANT) + place]) unit++;
    W2D_CALL(w2d_l9_drawArmy)(unit, (int8_t)battle[defends ? DEFENDER_SIDE : ATTACKER_SIDE], 0, x, y, 0, 0, 0, 0, 0,
        0, 0);
}

/* Opens the battle and draws both lines. A site's guards (guarded) attack with their own number under the neutral
 * shield. grid holds five row tops, then the even and the odd columns; x and y receive each army's place. */
void w2d_drawCombatLines(int16_t guarded, uint8_t *battle, const uint8_t *guards, int16_t *total, const int16_t *grid,
    int16_t *x, int16_t *y)
{
    W2D_CALL(w2d_l9_openCombat)();
    int16_t attackers = (int8_t)(guarded ? guards[GUARD_COUNT] : battle[ATTACKER_COUNT]);
    const int16_t defenders = (int8_t)battle[DEFENDER_COUNT];
    if (guarded) battle[ATTACKER_SIDE] = GUARD_SIDE;
    *total = (int16_t)(defenders + attackers);
    for (int i = 0; i < PLACES; i++)
        x[i] = y[i] = -1;
    for (int16_t first = 0; attackers > 0; first += ROW, attackers -= ROW)
        place_row(first, attackers < ROW ? attackers : ROW, grid, x, y);
    place_row(DEFENDERS, defenders, grid, x, y);
    for (int16_t i = 0; i < PLACES; i++)
        if (x[i] != -1) draw_army(battle, i, x[i], y[i]);
    W2D_CALL(w2d_l9_wait)(10);
}
