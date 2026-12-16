#include "lane8_d_ui.h"
#include "lane8_d_calls.h"
#include "lane4_calls.h"
#include "dialog_stock_ops.h"
#include <string.h>

#define DEFAULT_IDLE 0x08a901f4u /* 18a9:01f4, the idle routine that does nothing */

/* flags from ds:0x166a, busy from ds:0x1172: while any is set the screen does not idle. */
enum { FLAG_DIALOG = 0, FLAG_HELD = 2, FLAG_RELEASED = 6, BUSY_A = 0, BUSY_HELP = 2, BUSY_C = 4 };
/* An event: its kind and, for a key, the key. */
enum { EVENT_KIND = 0, EVENT_KEY = 2, NO_EVENT = 0, LEFT_PRESS = 1, LEFT_RELEASE = 2, RIGHT_PRESS = 3,
    RIGHT_RELEASE = 4, KEY_PRESS = 7, EVENT_BYTES = 16 };
enum { TRIM_AFTER = 30000, FOREVER = -1, FROM_BUTTON = 0, FROM_KEY = 1 };

/* The original keeps the event on its stack: event is left as it was found. */
void w2c_runUiEventLoop(uint8_t *flags, const uint8_t *busy, uint8_t *pressed, uint8_t *event)
{
    W2C_CALL(w2c_l8dSetIdle)(DEFAULT_IDLE);
    W2C_CALL(w2c_l8dRedrawBar)();
    W2C_CALL(w2c_l8dStartLoop)();
    int32_t turns = 0;
    for (int done = 0; !done;) {
        if (turns++ > TRIM_AFTER) {
            turns = 0;
            W2C_CALL(w2c_l4MemoryTrim)();
        }
        if (l4_word(flags, FLAG_HELD))
            W2C_CALL(w2c_l8dTrackHeld)();
        W2C_CALL(w2c_l8dPollInput)();
        W2C_CALL(w2c_l8dGetEvent)((uint32_t)FOREVER, event);
        switch (l4_word(event, EVENT_KIND)) {
        case NO_EVENT: {
            /* The idle work, then the button under the mouse and a press on the game screen. */
            W2C_CALL(w2c_l8dSoundPoll)();
            if (!l4_word(flags, FLAG_DIALOG) && !l4_word(busy, BUSY_C) && !l4_word(busy, BUSY_A)
                && !l4_word(busy, BUSY_HELP)) {
                W2C_CALL(w2c_l8dMapTick)();
                W2C_CALL(w2c_l8dMenuIdle)();
                W2C_CALL(w2c_l8dIdleRoutine)();
            }
            const int16_t at = W2C_CALL(w2c_l4ButtonAt)();
            if (at)
                l4_put(pressed, 0, at);
            const int16_t key = W2C_CALL(w2c_l8dGamePress)(0);
            done = key && W2C_CALL(w2c_l8dDispatchKey)(key, FROM_BUTTON);
            break;
        }
        case LEFT_PRESS:
        case RIGHT_PRESS:
            W2C_CALL(w2c_l8dMousePress)(event);
            break;
        case LEFT_RELEASE:
        case RIGHT_RELEASE:
            l4_put(flags, FLAG_RELEASED, 1);
            W2C_CALL(w2c_l8dRelease)(event);
            break;
        case KEY_PRESS:
            done = W2C_CALL(w2c_l8dDispatchKey)(l4_word(event, EVENT_KEY), FROM_KEY) != 0;
            break;
        default:
            break;
        }
    }
    memset(event, 0, EVENT_BYTES);
}

void w2c_activateTextPromptField(const uint8_t *box, const uint8_t *prompt)
{
    W2C_CALL(w2c_l4TextInput)(l4_word(box, 0), l4_word(box, 2), l4_word(box, 4), l4_word(box, 6),
        prompt + PROMPT_TEXT, l4_word(prompt, PROMPT_LIMIT), l4_word(prompt, PROMPT_WIDTH));
    W2C_CALL(w2c_l4MessageLooks)();
}
