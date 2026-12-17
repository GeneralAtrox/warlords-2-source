#include "dlane21_api.h"
#include "block_hooks.h"
#include "dlane21_calls.h"
#include <string.h>

/* DOS records use little-endian, often unaligned fields. */
#define W(p, off) (*(uint16_t *)(void *)(&(p)[off]))
#define S(p, off) ((int16_t)W(p, off))
#define D(p, off) (*(uint32_t *)(void *)(&(p)[off]))
#define LO(x) ((uint16_t)(x))
#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#include "dlane7_api.h"

/* 7c1f:0000  War3/Prefs.cpp:60. Save editable copies of three side arrays and four switches, then populate dialog 48. */
void w2d_openSidePreferences(uint8_t mode, uint8_t *game, uint16_t *prefs, uint8_t *sound, uint8_t *disabled, uint8_t *quiet, uint16_t *values, uint16_t *defaults, uint32_t *labels, uint16_t *calls)
{
    for (int i = 0; i < 8; ++i) {
        prefs[20 + i] = W(game, 0xd0 + 2 * i);
        prefs[12 + i] = W(game, 0xf0 + 2 * i);
        prefs[4 + i] = W(game, 0x147 + 2 * i);
    }
    prefs[2] = sound[0];
    prefs[3] = sound[1];
    prefs[1] = !*disabled;
    prefs[0] = !*quiet;
    sound[2] = mode;
    w2d_l21_openDialog(calls, 1, 48, 0x2f, 0x4362, 0, 0, 0x20, 0x4362, 0x25, 0x4362, 0x2a, 0x4362);
    for (uint16_t i = 0; i < 8; ++i) {
        w2d_l21_setString(calls, 2, LO(i + 17), LO(i * 20), 0x3ba8);
        if (!W(game, 0x137 + 2 * i)) {
            w2d_l21_setString(calls, 2, LO(i + 1), 0x11dc, 0x4573);
            continue;
        }
        w2d_l21_setString(calls, 2, LO(i + 9), 0x11e6, 0x4573);
        w2d_l21_setString(calls, 2, LO(i + 25), 0x11ec, 0x4573);
        w2d_l21_setString(calls, 2, LO(i + 33), 0x11f4, 0x4573);
        int rank = W(game, 0xc0 + 2 * i);
        int image = !prefs[20 + i] ? 28 + i % 2 : rank == 3 ? 30 : rank + (prefs[12 + i] ? 31 : 25);
        w2d_l21_setImage(calls, 3, LO(i + 1), LO(image));
    }
    for (int i = 0; i < 9; ++i)
        w2d_l21_setImage(calls, 3, LO(i + 9), values[i] == defaults[i] ? 55 : 56);
    int level = S(game, 0x114);
    w2d_l21_prefFormat(calls, 4, 0x11fc, 0x4573, LO(labels[W(game, 0x11a)]), HI(labels[W(game, 0x11a)]));
    w2d_l21_setString(calls, 2, 41, 0x99ee, 0x4573);
    int index = level > 2 ? 2 : level;
    w2d_l21_prefFormat(calls, 4, 0x1208, 0x4573, LO(labels[3 + index]), HI(labels[3 + index]));
    w2d_l21_setString(calls, 2, 42, 0x99ee, 0x4573);
    if (!level)
        w2d_l21_setImage(calls, 3, 16, 56);
    w2d_l21_refresh(calls, 5);
}

/* 7c1f:028a  War3/Prefs.cpp:208. Set paired controls for active sides and four global toggles. */
void w2d_sidePreferencesLegal(uint8_t *game, uint16_t *prefs, uint8_t *remote, uint16_t *calls)
{
    w2d_l21_button(calls, 1, 2, 0);
    w2d_l21_button(calls, 1, 1, 0);
    for (uint16_t i = 0; i < 8; ++i) {
        if (!W(game, 0x137 + 2 * i))
            continue;
        int type = prefs[20 + i], extra = prefs[12 + i], view = prefs[4 + i];
        w2d_l21_disable(calls, 2, LO(i + (type ? 35 : 43)));
        w2d_l21_button(calls, 1, LO(i + (type ? 43 : 35)), *remote ? 2 : 0);
        w2d_l21_disable(calls, 2, LO(i + (extra ? 11 : 3)));
        w2d_l21_button(calls, 1, LO(i + (extra ? 3 : 11)), *remote ? 2 : 0);
        w2d_l21_disable(calls, 2, LO(i + (view ? 27 : 19)));
        w2d_l21_button(calls, 1, LO(i + (view ? 19 : 27)), 0);
    }
    for (int i = 0; i < 4; ++i) {
        int on = prefs[i == 0 ? 2 : i == 1 ? 3 : 3 - i];
        int key = i == 0 ? 52 : i == 1 ? 51 : 51 + i;
        w2d_l21_disable(calls, 2, LO(key + (on ? 0 : 4)));
        w2d_l21_button(calls, 1, LO(key + (on ? 4 : 0)), 0);
    }
    w2d_l21_refresh(calls, 3);
}

/* 7c1f:0459  War3/Prefs.cpp:79. Button pairs edit a side or a global toggle. Keys fall through to button handling. */
int16_t w2d_sidePreferencesEvent(uint16_t *event, uint16_t *prefs, uint8_t *game, uint16_t *x, uint16_t *y, uint16_t *calls)
{
    uint16_t item = event[1];
    if (event[0] == 18) {
        w2d_l21_panelHelp(calls, 1, 48, 16, 0xc500);
        return 0;
    }
    if (event[0] != 5 && event[0] != 9)
        return 0;
    if (event[0] == 5 && item == 241)
        w2d_l21_helpKey(calls, 2);
    if (!item || item > 58)
        return 0;
    if (item <= 2) {
        w2d_l21_finishOptions(calls, 3, item == 1);
        return 0;
    }
    if (item >= 51) {
        int which = (item - 51) % 4;
        prefs[3 - which] = item < 55;
        w2d_l21_disable(calls, 4, item);
        w2d_l21_button(calls, 5, LO(item < 55 ? item + 4 : item - 4), 0);
        w2d_l21_drawLabel(calls, 6, LO(9 + which));
    } else {
        int side = (item - 3) % 8;
        int group = (item - 3) / 8;
        int field = group < 2 ? 12 : group < 4 ? 4 : 20;
        prefs[field + side] = LO(group >= 4 ? group == 4 : group % 2);
        if (field == 20 || (field == 12 && prefs[20 + side] == 1)) {
            if (field == 20 || group == 0)
                w2d_l21_restoreCell(calls, 7, LO(x[side] + 4), LO(y[side] + 24), LO(x[side] + 62), LO(y[side] + 66));
            int image = !prefs[20 + side] ? 28 + side % 2 :
                        W(game, 192 + 2 * side) + (prefs[12 + side] ? 31 : 25);
            w2d_l21_setImage(calls, 8, LO(side + 1), LO(image));
            w2d_l21_paintImage(calls, 9, LO(side + 1));
        }
        w2d_l21_disable(calls, 4, item);
        w2d_l21_button(calls, 5, LO(group % 2 ? item - 8 : item + 8), 0);
        if (field == 20)
            w2d_l21_paintField(calls, 10, LO(side + 9));
        if (group == 5)
            w2d_l21_paintField(calls, 10, LO(side + 33));
        if (field != 4)
            w2d_l21_paintField(calls, 10, LO(side + 25));
        if (group != 5)
            w2d_l21_paintField(calls, 10, LO(side + 33));
    }
    w2d_l21_refresh(calls, 11);
    return 0;
}

/* 7c1f:0961  Select the arrow cursor for dialog 48. */
void w2d_optionsCursor(uint16_t *calls)
{
    w2d_l21_cursor(calls, 1, 1);
}

/* 7c1f:096e  The 16-way switch only draws dialog 48 on flag 2. */
void w2d_optionsPrePost(int16_t flag, uint16_t *calls)
{
    if (flag == 2)
        w2d_l21_drawPanel(calls, 1, 48);
}

/* 7c1f:09b5  War3/Prefs.cpp:79. Apply saved choices only on OK. Write music, effects and two inverse switches as digits. */
void w2d_finishSidePreferences(int16_t apply, uint8_t *game, uint16_t *prefs, uint8_t *sound, uint8_t *disabled, uint8_t *quiet, uint8_t *remote, uint16_t *calls)
{
    w2d_l21_closeDialog(calls, 1);
    if (apply) {
        for (int i = 0; i < 8; ++i) {
            W(game, 0xd0 + 2 * i) = prefs[20 + i];
            W(game, 0xf0 + 2 * i) = prefs[12 + i];
            W(game, 0x147 + 2 * i) = prefs[4 + i];
            if (!prefs[20 + i]) {
                if (!*remote || game[0x191 + 20 * i] == w2d_l21_myNumber(calls, 2))
                    W(game, 0x147 + 2 * i) = 1;
                W(game, 0xc0 + 2 * i) = 2;
            }
        }
        if (!prefs[3])
            w2d_l21_stopMusic(calls, 3);
        else if (!sound[1])
            w2d_l21_startMusic(calls, 4, 0xffff);
        sound[0] = (uint8_t)prefs[2];
        sound[1] = (uint8_t)prefs[3];
        *disabled = !prefs[1];
        *quiet = !prefs[0];
        w2d_l21_prefPathLong(calls, 5, 2, 1);
        uint16_t file = w2d_l21_openIndex(calls, 6, 0x8302);
        if ((int16_t)file >= 0) {
            w2d_l21_writePrefs(calls, 7, file, LO(0x3030 + sound[1] + sound[0] * 256), LO(0x3030 + !*disabled + !*quiet * 256));
            w2d_l21_closeIndex(calls, 8, file);
        }
    }
    if (!sound[2])
        w2d_l21_restoreBoard(calls, 9);
}

/* 7c1f:0b40  Set the pending word at DS:1218. */
void w2d_optionsMarkPending(uint16_t *pending)
{
    *pending = 1;
}
