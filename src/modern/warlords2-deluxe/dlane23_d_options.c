#include "dlane23_d.h"

/* The game options dialog of Deluxe 2.2.4 (segment 9b74, dialog 0x27; War3 Options.cpp). The dialog edits its own
   copy of the 11 option bytes: byte 0 the neutral strength (0-2), bytes 1-4 and 7-10 on/off switches, byte 5 a
   switch stored inverted, byte 6 a setting of 0, 1 or 15. Byte 6's high value and the presets are the game's. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x4462, offset)

enum { DIALOG = 0x27, OPTION_BYTES = 11, CURSOR_POINTER = 1, BUTTON_UP = 0, BUTTON_DOWN = 10 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_HELP = 18, KEY_CAPTURE = 0xf1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { NEUTRALS = 0, INVERTED = 5, SETTING = 6, SETTING_HIGH = 15, PRESETS = 3, SWITCHES = 9 };
enum { BUTTON_NEUTRALS = 10, BUTTON_SETTING = 13, BUTTON_OFF = 16, BUTTON_OKAY = 25, BUTTON_CANCEL = 26 };
enum { BUTTON_PRESET = 27, FIRST_LABEL = 2, MESSAGE_OPTIONS = 0x43 };

/* Switch k (buttons k + 1 on and k + 16 off, label k + 2) and its option byte. */
static const uint8_t SWITCH_BYTE[SWITCHES] = { 1, 2, 3, 4, 5, 7, 8, 9, 10 };
static const uint8_t SETTING_VALUE[3] = { 0, 1, SETTING_HIGH };

/* 2.2.4 9b74:0000: copies the caller's options, opens the dialog and marks its buttons. */
void w2d_openGameOptions(const uint8_t *source, uint8_t *options)
{
    for (int16_t i = 0; i < OPTION_BYTES; ++i)
        options[i] = source[i];
    W2D_CALL(w2d_l23_d_openDialog)(DIALOG, HANDLER(0x34), HANDLER(0x39), HANDLER(0x25), HANDLER(0x2a),
        HANDLER(0x2f));
    W2D_CALL(w2d_l23_d_markAllButtons)();
    W2D_CALL(w2d_l23_d_notifyView)();
}

/* 2.2.4 9b74:0051: okay and cancel up; preset, neutral and setting buttons down when they hold; each switch
   disables the button of its state and raises the other. */
void w2d_gameOptionsLegal(const uint8_t *options)
{
    W2D_CALL(w2d_l23_d_setButton)(BUTTON_OKAY, BUTTON_UP);
    W2D_CALL(w2d_l23_d_setButton)(BUTTON_CANCEL, BUTTON_UP);
    for (int16_t k = 0; k < PRESETS; ++k) {
        const uint8_t match = W2D_CALL(w2d_l23_d_matchOptions)(k, options);
        W2D_CALL(w2d_l23_d_setButton)((int16_t)(BUTTON_PRESET + k), match ? BUTTON_DOWN : BUTTON_UP);
    }
    for (int16_t k = 0; k < PRESETS; ++k)
        W2D_CALL(w2d_l23_d_setButton)((int16_t)(BUTTON_NEUTRALS + k),
            options[NEUTRALS] == k ? BUTTON_DOWN : BUTTON_UP);
    for (int16_t k = 0; k < SWITCHES; ++k) {
        const uint8_t byte = SWITCH_BYTE[k];
        const int on = byte == INVERTED ? options[byte] == 0 : options[byte] != 0;
        const int16_t buttonOn = (int16_t)(k + 1), buttonOff = (int16_t)(k + BUTTON_OFF);
        W2D_CALL(w2d_l23_d_disableButton)(on ? buttonOn : buttonOff);
        W2D_CALL(w2d_l23_d_setButton)(on ? buttonOff : buttonOn, BUTTON_UP);
        if (byte == INVERTED)
            for (int16_t v = 0; v < 3; ++v)
                W2D_CALL(w2d_l23_d_setButton)((int16_t)(BUTTON_SETTING + v),
                    options[SETTING] == SETTING_VALUE[v] ? BUTTON_DOWN : BUTTON_UP);
    }
    W2D_CALL(w2d_l23_d_refresh)();
}

/* A switch, neutral, setting or preset button (1-24, 27-29). Returns whether the view is to be notified. */
static int options_button(int16_t button, uint8_t *options)
{
    if (button >= 1 && button <= SWITCHES) {
        const uint8_t byte = SWITCH_BYTE[button - 1];
        options[byte] = byte == INVERTED ? 0 : 1;
        W2D_CALL(w2d_l23_d_markLabel)((int16_t)(button + FIRST_LABEL - 1));
    } else if (button >= BUTTON_OFF && button < BUTTON_OFF + SWITCHES) {
        const uint8_t byte = SWITCH_BYTE[button - BUTTON_OFF];
        options[byte] = byte == INVERTED ? 1 : 0;
        W2D_CALL(w2d_l23_d_markLabel)((int16_t)(button - BUTTON_OFF + FIRST_LABEL));
    } else if (button >= BUTTON_NEUTRALS && button < BUTTON_NEUTRALS + PRESETS) {
        options[NEUTRALS] = (uint8_t)(button - BUTTON_NEUTRALS);
    } else if (button >= BUTTON_SETTING && button < BUTTON_SETTING + 3) {
        options[SETTING] = SETTING_VALUE[button - BUTTON_SETTING];
    } else if (button >= BUTTON_PRESET && button < BUTTON_PRESET + PRESETS) {
        W2D_CALL(w2d_l23_d_setOptions)((int16_t)(button - BUTTON_PRESET), options);
        for (int16_t k = 0; k < SWITCHES; ++k)
            W2D_CALL(w2d_l23_d_markLabel)((int16_t)(k + FIRST_LABEL));
    } else {
        return 0;
    }
    return 1;
}

/* 2.2.4 9b74:02e2: the capture key, help, okay (send the options), cancel and the option buttons
   (jump table at 9b74:04ae). Always 0. */
int16_t w2d_gameOptionsEvent(const int16_t *event, uint8_t *options)
{
    const int16_t message = event[EVENT_MESSAGE];
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l23_d_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (message == BUTTON_OKAY || message == BUTTON_CANCEL) {
            if (message == BUTTON_OKAY)
                W2D_CALL(w2d_l23_d_sendData)(MESSAGE_OPTIONS, options, OPTION_BYTES);
            W2D_CALL(w2d_l23_d_closeDialog)();
        } else if (options_button(message, options)) {
            W2D_CALL(w2d_l23_d_notifyView)();
        }
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l23_d_viewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 9b74:04e8. */
void w2d_gameOptionsCursor(void)
{
    W2D_CALL(w2d_l23_d_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 9b74:04f5: the shadow once opened, a view notice on phase 16 (jump table at 9b74:0523). */
void w2d_gameOptionsPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l23_d_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l23_d_notifyView)();
}

/* 2.2.4 9b74:0543: the draw handler switches on its id with no arms (War3 Options.cpp:453). */
void w2d_gameOptionsDraw(int16_t id)
{
    (void)id;
}
