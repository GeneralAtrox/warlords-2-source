#include "dlane6_ui.h"
int16_t w2d_keyModifiers(uint8_t flags)
{
    return (int16_t)(((flags & 8) ? 4 : 0) | ((flags & 4) ? 1 : 0) | ((flags & 3) ? 2 : 0));
}

int16_t w2d_xFastKeysCheck(int16_t key, uint8_t *enabled)
{
    return *enabled ? W2D_CALL(w2d_l6_fast)(key) : 0;
}

void w2d_xWaitKey(uint8_t *enabled)
{
    uint8_t restore = *enabled;
    if (restore) W2D_CALL(w2d_l6_off)();
    W2D_CALL(w2d_l6_wait)();
    if (restore) W2D_CALL(w2d_l6_on)();
}

int16_t w2d_xGetNextKey(uint8_t *enabled)
{
    uint8_t restore = *enabled;
    int16_t key;
    if (restore) W2D_CALL(w2d_l6_off)();
    while ((key = W2D_CALL(w2d_l6_nextKey)()) == 0)
        W2D_CALL(w2d_l6_poll)();
    if (restore) W2D_CALL(w2d_l6_on)();
    return key;
}

int16_t w2d_xGetKey(uint8_t *enabled)
{
    uint8_t ascii, scan;
    if (*enabled) return 0;
    W2D_CALL(w2d_l6_readKey)(&ascii, &scan);
    if (ascii) return ascii;
    return scan ? (int16_t)(scan + 128) : 0;
}

void w2d_handleKeys(uint8_t *mode, int16_t *pos, uint8_t *mods, uint8_t *buttons, int16_t *event, int16_t *menu, int16_t *button)
{
    int16_t key;
    uint32_t now;
    uint8_t shortcuts;
    if (mode[0]) return;
    key = W2D_CALL(w2d_l6_dequeue)();
    if (!key) return;
    event[0] = 5;
    event[7] = pos[0];
    event[8] = pos[1];
    now = W2D_CALL(w2d_l6_tick)();
    memcpy(&event[5], &now, 4);
    event[9] = w2d_keyModifiers(*mods);
    shortcuts = mode[1];
    do {
        int16_t *out = event;
        int16_t id = key;
        if (W2D_CALL(w2d_l6_editKey)(key)) continue;
        if (shortcuts) {
            if (W2D_CALL(w2d_l6_scrollKey)(key)) continue;
            id = W2D_CALL(w2d_l6_menuKey)(key);
            if (id >= 0) {
                out = menu;
                memcpy(out, event, 22);
                out[0] = 10;
            } else {
                id = W2D_CALL(w2d_l6_buttonKey)(key);
                if (id >= 0) {
                    out = button;
                    memcpy(out, event, 22);
                    out[0] = 9;
                } else id = key;
            }
        }
        out[1] = id;
        out[2] = id < 0 ? -1 : 0;
        W2D_CALL(w2d_l6_event)(out);
        if (out == button) {
            int16_t saved, index = W2D_CALL(w2d_l6_buttonIndex)(id);
            memcpy(&saved, &buttons[index * 33], 2);
            W2D_CALL(w2d_l6_button)(id, 1);
            W2D_CALL(w2d_l6_waitTicks)(1);
            W2D_CALL(w2d_l6_button)(id, saved);
        }
    } while ((key = W2D_CALL(w2d_l6_dequeue)()) != 0);
}

