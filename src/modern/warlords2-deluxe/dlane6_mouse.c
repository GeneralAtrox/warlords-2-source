#include "dlane6_ui.h"

/* Mouse snapshot words from DS:35b2 and button capture from DS:349a. */
enum {
    ANIMATION, HELP, MOUSE_X, MOUSE_Y, SHAPE, AREA, SCROLL,
    LEFT, RIGHT, LAST_X, LAST_Y, PREV_X, PREV_Y, FLUSH
};
enum { DOWN_ID, HOVER_ID, DOWN_INDEX, HOVER_INDEX };

static int canRestore(const uint8_t *buttons, int16_t index)
{
    int16_t state;
    memcpy(&state, &buttons[index * 33], 2);
    return state != 2 && state != 10 && state != -1;
}

static void sendMouse(int16_t *event, int16_t type, int16_t x, int16_t y)
{
    event[0] = type;
    event[7] = x;
    event[8] = y;
    W2D_CALL(w2d_l6_event)(event);
}

static void mouseValue(int16_t *field, int16_t value)
{
    field[0] = value;
    field[1] = value < 0 ? -1 : 0;
}

static void readTransitions(int16_t *counts)
{
    int16_t x, y;
    W2D_CALL(w2d_l6_transitions)(1, &counts[3], &x, &y);
    W2D_CALL(w2d_l6_transitions)(2, &counts[2], &x, &y);
    W2D_CALL(w2d_l6_transitions)(-1, &counts[1], &x, &y);
    W2D_CALL(w2d_l6_transitions)(-2, &counts[0], &x, &y);
}

static void mouseMenu(int16_t *event, int16_t menu, int16_t button,
                      const int16_t *state, const int16_t *origin)
{
    int16_t choice = W2D_CALL(w2d_l6_track)(menu, button);
    if (choice >= 0) {
        mouseValue(&event[1], choice);
        sendMouse(event, 10, (int16_t)(state[MOUSE_X] - origin[0]),
                  (int16_t)(state[MOUSE_Y] - origin[1]));
    }
}

void w2d_handleMouse(int16_t *state, uint32_t *last, int16_t *capture, int16_t *depth, uint8_t *buttons, uint8_t *mods, int16_t *origin, int16_t *counts, int16_t *event)
{
    uint32_t mask, now;
    int16_t x, y, id, menu, bits;
    int leftDown, leftUp, rightDown, rightUp, moved, held;
    int areaEvent = 0, dragging = 0, scrolling = 0;
    if (state[FLUSH]) {
        state[FLUSH] = 0;
        readTransitions(counts);
        W2D_CALL(w2d_l6_mouse)(&x, &y, &bits);
        state[LAST_X] = x;
        state[LAST_Y] = y;
        state[LEFT] = bits & 1;
        state[RIGHT] = bits & 2;
    }
    mask = W2D_CALL(w2d_l6_mask)();
    now = W2D_CALL(w2d_l6_tick)();
    memcpy(&event[5], &now, 4);
    event[9] = w2d_keyModifiers(*mods);
    readTransitions(counts);
    if (state[ANIMATION] && (int32_t)(*last + 3) < (int32_t)now) {
        int16_t saved = state[SHAPE];
        *last = now;
        state[SHAPE] = -1;
        W2D_CALL(w2d_l6_animate)(state[ANIMATION]);
        state[SHAPE] = saved;
    }

    /* An equal nonzero pair represents a press and release in one poll. */
    leftDown = counts[3] && counts[3] >= counts[1];
    leftUp = counts[1] && counts[1] >= counts[3];
    rightDown = counts[2] && counts[2] >= counts[0];
    rightUp = counts[0] && counts[0] >= counts[2];
    if (counts[3] != counts[1]) state[LEFT] = (int16_t)(counts[3] > counts[1]);
    if (counts[2] != counts[0]) state[RIGHT] = (int16_t)(counts[2] > counts[0]);
    held = state[LEFT] || state[RIGHT];
    moved = state[MOUSE_X] != state[LAST_X] || state[MOUSE_Y] != state[LAST_Y];
    state[LAST_X] = state[MOUSE_X];
    state[LAST_Y] = state[MOUSE_Y];
    x = (int16_t)(state[MOUSE_X] - origin[0]);
    y = (int16_t)(state[MOUSE_Y] - origin[1]);

    if (leftDown && !state[HELP] && (mask & 0x1ce02)) {
        if (!state[AREA] && !state[SCROLL] && (mask & 0x200) && (id = W2D_CALL(w2d_l6_hitButton)(x, y)) != 0) {
            capture[DOWN_ID] = id;
            capture[DOWN_INDEX] = W2D_CALL(w2d_l6_buttonIndex)(id);
        } else if (!state[AREA] && (mask & 0x800) && (id = W2D_CALL(w2d_l6_hitArea)(x, y)) != 0) {
            mouseValue(&event[1], id);
            mouseValue(&event[3], 1);
            sendMouse(event, 11, x, y);
            areaEvent = 1;
            state[AREA] = id;
        } else if (!state[AREA] && !state[SCROLL]) {
            if (!*depth && (mask & 0x400) && !leftUp && W2D_CALL(w2d_l6_titleAt)(x, y, &menu)) {
                mouseMenu(event, menu, 1, state, origin);
            } else if ((mask & 0x4000) && (id = W2D_CALL(w2d_l6_editAt)(x, y)) != 0) {
                W2D_CALL(w2d_l6_activate)(id);
            } else if ((mask & 0x8000) && W2D_CALL(w2d_l6_scrollAt)(x, y, 1, 0)) {
                scrolling = 1;
            } else if (!((mask & 0x10000) && W2D_CALL(w2d_l6_listAt)(x, y)) && (mask & 2)) {
                sendMouse(event, 1, x, y);
            }
        }
    }
    if (leftUp && !state[HELP] && (mask & 4)) {
        if ((mask & 0x200) && capture[DOWN_ID] && !state[AREA] && !state[SCROLL] &&
            (id = W2D_CALL(w2d_l6_hitButton)(x, y)) != 0 && id == capture[DOWN_ID]) {
            mouseValue(&event[1], id);
            sendMouse(event, 9, x, y);
            W2D_CALL(w2d_l6_press)(id, 1);
            W2D_CALL(w2d_l6_button)(id, 0);
            capture[DOWN_ID] = 0;
        } else if (state[AREA] && !state[SCROLL] && !held && (mask & 0x1000)) {
            mouseValue(&event[1], state[AREA]);
            mouseValue(&event[3], 1);
            sendMouse(event, 12, x, y);
            state[AREA] = 0;
            areaEvent = 1;
        } else if (state[SCROLL] && (mask & 0x8000)) {
            W2D_CALL(w2d_l6_scrollAt)(x, y, 0, 0x10000);
            scrolling = 1;
        } else {
            if (capture[DOWN_ID]) {
                if (canRestore(buttons, capture[DOWN_INDEX])) W2D_CALL(w2d_l6_button)(capture[DOWN_ID], 0);
                capture[DOWN_ID] = 0;
            }
            sendMouse(event, 2, x, y);
        }
    }
    if (rightDown && (mask & 0x44408) && !state[AREA] && !state[SCROLL]) {
        if (!*depth && (mask & 0x400) && !rightUp && W2D_CALL(w2d_l6_titleAt)(x, y, &menu)) {
            mouseMenu(event, menu, 2, state, origin);
        } else if ((mask & 0x800) && (id = W2D_CALL(w2d_l6_hitArea)(x, y)) != 0) {
            mouseValue(&event[1], id);
            mouseValue(&event[3], 2);
            sendMouse(event, 11, x, y);
            areaEvent = 1;
            state[AREA] = id;
        } else if ((mask & 0x4000) && (id = W2D_CALL(w2d_l6_editAt)(x, y)) != 0) {
            W2D_CALL(w2d_l6_activate)(id);
        } else if ((mask & 0x40000) && !state[HELP] && !capture[DOWN_ID] && (id = W2D_CALL(w2d_l6_hitAll)(x, y)) != 0) {
            state[HELP] = id;
            mouseValue(&event[1], id);
            sendMouse(event, 18, x, y);
        } else if (mask & 8) sendMouse(event, 3, x, y);
    }
    if (rightUp && (mask & 16)) {
        if (state[AREA] && !state[HELP] && !state[SCROLL] && (mask & 0x1000) && !held) {
            mouseValue(&event[1], state[AREA]);
            mouseValue(&event[3], 2);
            sendMouse(event, 12, x, y);
            state[AREA] = 0;
            areaEvent = 1;
        } else if (state[HELP]) {
            state[HELP] = 0;
            mouseValue(&event[1], 0);
            sendMouse(event, 19, x, y);
        } else if (!state[AREA] && !state[SCROLL]) sendMouse(event, 4, x, y);
    }

    if (!areaEvent && state[AREA] && held && (mask & 0x2000) && !capture[DOWN_ID]) {
        mouseValue(&event[1], state[AREA]);
        sendMouse(event, moved ? 13 : 21, x, y);
        dragging = 1;
    }
    if (state[SCROLL] && !scrolling && !state[AREA] && held && !capture[DOWN_ID]) {
        W2D_CALL(w2d_l6_scrollAt)(x, y, 0, 1);
        scrolling = 1;
    }
    if (!dragging && !scrolling && (mask & 0x80) && !capture[DOWN_ID] && moved) {
        mouseValue(&event[1], x);
        mouseValue(&event[3], y);
        sendMouse(event, 7, x, y);
    }
    if (!dragging && (mask & 0x100) && !capture[DOWN_ID] && moved) {
        mouseValue(&event[1], (int16_t)(x - state[PREV_X]));
        mouseValue(&event[3], (int16_t)(y - state[PREV_Y]));
        sendMouse(event, 8, x, y);
    }
    if ((mask & 0x200) && !state[SCROLL] && !state[AREA]) {
        id = W2D_CALL(w2d_l6_hitButton)(x, y);
        if (capture[DOWN_ID]) {
            if (id || canRestore(buttons, capture[DOWN_INDEX]))
                W2D_CALL(w2d_l6_button)(capture[DOWN_ID], (int16_t)(id == capture[DOWN_ID]));
        } else if (id) {
            if (capture[HOVER_ID] && capture[HOVER_ID] != id) W2D_CALL(w2d_l6_button)(capture[HOVER_ID], 0);
            W2D_CALL(w2d_l6_button)(id, 3);
            capture[HOVER_ID] = id;
            capture[HOVER_INDEX] = W2D_CALL(w2d_l6_buttonIndex)(id);
            if (mask & 0x100000) {
                mouseValue(&event[1], id);
                sendMouse(event, 20, x, y);
            }
        } else {
            if (capture[HOVER_ID] && canRestore(buttons, capture[HOVER_INDEX])) {
                W2D_CALL(w2d_l6_button)(capture[HOVER_ID], 0);
                if (mask & 0x100000) {
                    mouseValue(&event[1], 0);
                    sendMouse(event, 20, x, y);
                }
            }
            capture[HOVER_ID] = 0;
        }
    }
    state[PREV_X] = x;
    state[PREV_Y] = y;
    if (!held) state[AREA] = 0;
}

