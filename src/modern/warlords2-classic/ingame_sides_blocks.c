#include "ingame_sides_blocks.h"
#include "lane4_calls.h"
#include <string.h>

/* layout: where the rows and labels go, as x and y words. */
enum { LEVEL_NAMES = 0, BOXES = 0x10, TITLES = 0x20, NAME_AT = 0x30, HUMAN_AT = 0x50, LEVEL_AT = 0x70,
    ENHANCED_AT = 0x90, OBSERVE_AT = 0xb0, ROW_AREAS = 0xd0, SOUND_BOXES = 0x110, SOUND_LABELS = 0x11c };
/* labels: the texts of ds:0xc0c. */
enum { NAME = 0, HUMAN = 5, ENHANCED = 11, OBSERVE = 20, NOT_USED = 28, DECEASED = 37, MUSIC = 47, EFFECTS = 53,
    SPEECH = 61 };
enum { BOX_PICTURE = 8 };

void w2c_openInGameSidesDialogBlock(int16_t from_game, uint8_t *menu_locked, uint8_t *opened_from)
{
    W2C_CALL(w2c_l4DialogOpen)(4);
    W2C_CALL(w2c_l4UseScreen)(9);
    W2C_CALL(w2c_l4DrawSides)(-1, 1);
    l4_put(menu_locked, 0, 1);
    l4_put(opened_from, 0, from_game);
    W2C_CALL(w2c_l4SidesLooks)();
}

void w2c_closeInGameSidesDialog(uint8_t *menu_locked, const uint8_t *opened_from)
{
    W2C_CALL(w2c_l4DialogClose)();
    if (l4_word(opened_from, 0)) {
        W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
        return;
    }
    l4_put(menu_locked, 0, 0);
    W2C_CALL(w2c_l4UseScreen)(0);
    W2C_CALL(w2c_l4TurnLoop)();
}

void w2c_setInGameSidesLooks(const uint8_t *drivers, const uint8_t *active)
{
    W2C_CALL(w2c_l4SetLook)(0xfb, 1);
    W2C_CALL(w2c_l4SetLook)(0x114, drivers[1] ? 1 : 2);
    W2C_CALL(w2c_l4SetLook)(0x115, drivers[0] ? 1 : 2);
    W2C_CALL(w2c_l4SetLook)(0x116, 1);
    for (int16_t side = 0; side < 8; ++side)
        for (int16_t column = 0; column < 3; ++column) {
            int16_t button = 0xfc + side + 8 * column;
            if (l4_word(active, 2 * side)) W2C_CALL(w2c_l4SetLook)(button, 1);
            else W2C_CALL(w2c_l4Hide)(button);
        }
}

static void draw_box(const uint8_t *layout, int at, int second)
{
    const uint8_t *box = layout + BOXES + 8 * second;
    W2C_CALL(w2c_l4Part)(BOX_PICTURE, l4_word(box, 0), l4_word(box, 2), l4_word(box, 4), l4_word(box, 6),
        l4_word(layout, at), l4_word(layout, at + 2));
}

static void draw_row(const uint8_t *scenario, const uint8_t *layout, const uint8_t *labels, int side)
{
    const char *name = (const char *)scenario + SCN_NAME_BYTES * side;
    int16_t x = l4_word(layout, LEVEL_AT + 4 * side), y = l4_word(layout, LEVEL_AT + 4 * side + 2);
    int computer = l4_word(scenario, SCN_COMPUTER + 2 * side) != 0;
    W2C_CALL(w2c_l4Font)(2, l4_word(scenario, SCN_INK + 2 * side), l4_word(scenario, SCN_EDGE + 2 * side), 3);
    W2C_CALL(w2c_l4TextRightOwn)(l4_word(layout, NAME_AT + 4 * side), l4_word(layout, NAME_AT + 4 * side + 2),
        (const uint8_t *)name);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    if (!l4_word(scenario, SCN_ACTIVE + 2 * side)) {
        if (strcmp(name, (const char *)labels + NOT_USED)) W2C_CALL(w2c_l4TextAtOwn)(x, y, labels + DECEASED);
        return;
    }
    draw_box(layout, HUMAN_AT + 4 * side, computer);
    int level = computer ? l4_word(scenario, SCN_LEVEL + 2 * side) : 3;
    W2C_CALL(w2c_l4TextAt)(x, y, l4_long(layout, LEVEL_NAMES + 4 * level));
    draw_box(layout, ENHANCED_AT + 4 * side, !l4_word(scenario, SCN_ENHANCED + 2 * side));
    if (computer) draw_box(layout, OBSERVE_AT + 4 * side, !l4_word(scenario, SCN_OBSERVE + 2 * side));
}

void w2c_drawInGameSidesList(int16_t only, int16_t clear_row, const uint8_t *scenario, const uint8_t *layout,
    const uint8_t *labels, const uint8_t *flags, const uint8_t *speech_off)
{
    static const uint8_t title[3] = {HUMAN, ENHANCED, OBSERVE}, sound[3] = {MUSIC, EFFECTS, SPEECH};
    int first = only == -2 ? 8 : only < 0 ? 0 : only, last = only < 0 ? 8 : only + 1;
    W2C_CALL(w2c_l4MouseHide)();
    if (only < 0) {
        int side = l4_word(scenario, SCN_SIDE);
        W2C_CALL(w2c_l4Font)(2, l4_word(scenario, SCN_INK + 2 * side), l4_word(scenario, SCN_EDGE + 2 * side), 3);
        W2C_CALL(w2c_l4TextRightOwn)(l4_word(layout, TITLES), l4_word(layout, TITLES + 2), labels + NAME);
        for (int i = 0; i < 3; ++i)
            W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, TITLES + 4 + 4 * i), l4_word(layout, TITLES + 6 + 4 * i),
                labels + title[i]);
    }
    for (int side = first; side < last; ++side) {
        int top = l4_word(layout, ROW_AREAS + 8 * side + 2) - 50;
        if (only >= 0 && clear_row)
            W2C_CALL(w2c_l4RestoreRect)(0, (int16_t)top, 0, (int16_t)(0x168 - top - 0x1d));
        draw_row(scenario, layout, labels, side);
    }
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    draw_box(layout, SOUND_BOXES, !l4_word(flags, 2));
    draw_box(layout, SOUND_BOXES + 4, !l4_word(flags, 0));
    draw_box(layout, SOUND_BOXES + 8, l4_word(speech_off, 0));
    for (int i = 0; i < 3; ++i)
        W2C_CALL(w2c_l4TextAtOwn)(l4_word(layout, SOUND_LABELS + 4 * i), l4_word(layout, SOUND_LABELS + 4 * i + 2),
            labels + sound[i]);
    W2C_CALL(w2c_l4MouseShow)();
}

static void flip(uint8_t *switches, int side, int clear_row)
{
    l4_put(switches, 2 * side, !l4_word(switches, 2 * side));
    W2C_CALL(w2c_l4DrawSides)((int16_t)side, (int16_t)clear_row);
    W2C_CALL(w2c_l4SidesLooks)();
}

void w2c_cycleInGameSideControl(int16_t side, uint8_t *switches)
{
    flip(switches, side, 1);
}

void w2c_toggleInGameSideEnhanced(int16_t side, uint8_t *switches)
{
    flip(switches, side, 0);
}

void w2c_toggleInGameSideObserve(int16_t side, uint8_t *switches)
{
    flip(switches, side, 0);
}

void w2c_toggleAndSaveSoundOptions(int16_t which, uint8_t *flags, uint8_t *speech_off, uint8_t *work)
{
    uint8_t *changed = which == 2 ? speech_off : which ? flags : flags + 2;
    if (!which) {
        W2C_CALL(w2c_l4MusicOff)();
        W2C_CALL(w2c_l4MusicOn)();
    }
    l4_put(changed, 0, !l4_word(changed, 0));
    if (!which && l4_word(flags, 2)) W2C_CALL(w2c_l4PlayCue)(1);
    W2C_CALL(w2c_l4DrawSides)(-2, 0);
    W2C_CALL(w2c_l4SidesLooks)();
    int16_t file = W2C_CALL(w2c_l4Open)(W2C_CALL(w2c_l4FileText)(0x44, 0), 9);
    if (file < 0) return;
    work[0] = (uint8_t)('0' + flags[2]);
    work[1] = (uint8_t)('0' + flags[0]);
    work[2] = (uint8_t)('0' + !l4_word(speech_off, 0));
    W2C_CALL(w2c_l4Write)(file, work, 3);
    W2C_CALL(w2c_l4Close)(file);
    memset(work, 0, 3);
}
