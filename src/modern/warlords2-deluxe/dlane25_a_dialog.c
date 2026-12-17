#include "dlane25_a.h"

/* The rankings dialog's handlers (segment b743) and the user-defined buttons dialog's handlers (segment b8b3),
   Deluxe 2.2.4. */

enum { POINTER = 1, PHASE_OPEN = 2, PHASE_TOP = 16 };
enum { RANKINGS_DIALOG = 0x24, BUTTONS_DIALOG = 0x26, HANDLERS = 0x4539 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_PRESS = 0xb, EVENT_HELP = 0x12, CAPTURE_KEY = 0xf1 };
enum { CLOSE_BUTTON = 1, FIRST_COMMAND_BUTTON = 2, COMMANDS = 21, AREAS = 4, BUTTON_ON = 10 };
enum { SLOT_WIDTH = 0x1f, SLOT_HEIGHT = 0x1c, CITY_X = 0, CITY_Y = 1 };

/* A dialog's pre/post phase (16-entry jump tables at b743:033f and b8b3:019c): phase 2 calls b15b:0000 with the
   dialog, phase 16 notifies the view; phases 1, 4 and 8 have arms that do nothing. */
static void dialog_phase(int16_t phase, int16_t dialog)
{
    switch (phase) {
    case PHASE_OPEN:
        W2D_CALL(w2d_l25_a_phaseHelp)(dialog);
        break;
    case PHASE_TOP:
        W2D_CALL(w2d_l25_a_notifyView)();
        break;
    default:
        break;
    }
}

/* 2.2.4 b743:0306: the rankings dialog's cursor, the pointer. */
void w2d_rankingsCursor(void)
{
    W2D_CALL(w2d_l25_a_setCursor)(POINTER);
}

/* 2.2.4 b743:0313: the rankings dialog's pre/post phases. */
void w2d_rankingsPrePost(int16_t phase)
{
    dialog_phase(phase, RANKINGS_DIALOG);
}

/* 2.2.4 b743:035f: the rankings dialog's empty third handler. */
void w2d_rankingsDrawStub(void)
{
}

/* 2.2.4 b8b3:0000: menu command 5, opens the user-defined buttons dialog with its five handlers (overlay thunks at
   4539:005c phase b8b3:0170, 0061 b8b3:01bc, 004d event b8b3:0092, 0052 b8b3:003a, 0057 cursor b8b3:0163). */
void w2d_openUserButtons(void)
{
    W2D_CALL(w2d_l25_a_openDialog)(BUTTONS_DIALOG, L25A_FAR(HANDLERS, 0x5c), L25A_FAR(HANDLERS, 0x61),
        L25A_FAR(HANDLERS, 0x4d), L25A_FAR(HANDLERS, 0x52), L25A_FAR(HANDLERS, 0x57));
    W2D_CALL(w2d_l25_a_drawDialog)(0);
    W2D_CALL(w2d_l25_a_notifyView)();
}

/* 2.2.4 b8b3:003a: the dialog's command buttons (2..22) show the edited slot's command, the four slot areas are
   enabled and button 1 is plain. */
void w2d_userButtonsSetButtons(const int16_t *slots, const int16_t *current)
{
    for (int16_t command = 0; command < COMMANDS; command++)
        W2D_CALL(w2d_l25_a_setButton)((int16_t)(command + FIRST_COMMAND_BUTTON),
            slots[*current] == command ? BUTTON_ON : 0);
    for (int16_t area = 0; area < AREAS; area++)
        W2D_CALL(w2d_l25_a_enableArea)((int16_t)(area + 1));
    W2D_CALL(w2d_l25_a_setButton)(CLOSE_BUTTON, 0);
    W2D_CALL(w2d_l25_a_refresh)();
}

/* 2.2.4 b8b3:0092: the dialog's events (type table at b8b3:0153): the capture key, the close and command buttons,
   a press on a slot (a double click is help, through this function again), help. Answers 0. */
int16_t w2d_userButtonsEvent(int16_t *event)
{
    const int16_t message = event[1];
    switch (event[0]) {
    case EVENT_KEY:
        if (message == CAPTURE_KEY)
            W2D_CALL(w2d_l25_a_capture)();
        break;
    case EVENT_BUTTON:
        if (message == CLOSE_BUTTON)
            W2D_CALL(w2d_l25_a_closeUserButtons)();
        else
            W2D_CALL(w2d_l25_a_setUserCommand)((int16_t)(message - FIRST_COMMAND_BUTTON));
        break;
    case EVENT_PRESS:
        if (event[3] == 2 && event[4] == 0) {
            event[0] = EVENT_HELP;
            return w2d_userButtonsEvent(event);
        }
        W2D_CALL(w2d_l25_a_selectSlot)((int16_t)(W2D_CALL(w2d_l25_a_areaAt)(event[7], event[8]) - 1));
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l25_a_viewHelp)(BUTTONS_DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 b8b3:0163: the dialog's cursor, the pointer. */
void w2d_userButtonsCursor(void)
{
    W2D_CALL(w2d_l25_a_setCursor)(POINTER);
}

/* 2.2.4 b8b3:0170: the dialog's pre/post phases. */
void w2d_userButtonsPrePost(int16_t phase)
{
    dialog_phase(phase, BUTTONS_DIALOG);
}

/* 2.2.4 b8b3:01bc: the dialog's empty third handler. */
void w2d_userButtonsDrawStub(void)
{
}

/* 2.2.4 b8b3:01c1: closes the dialog: saves UDB.CUR, redraws the main screen's buttons and the main screen. */
void w2d_closeUserButtons(void)
{
    W2D_CALL(w2d_l25_a_saveButtons)();
    W2D_CALL(w2d_l25_a_drawButtons)();
    W2D_CALL(w2d_l25_a_closeDialog)();
    W2D_CALL(w2d_l25_a_afterDialog)();
    W2D_CALL(w2d_l25_a_refreshMain)(0, 0, 0);
}

/* 2.2.4 b8b3:01e8: gives the edited slot a command and redraws the dialog without reading the texts again. */
void w2d_setUserButtonCommand(int16_t command, int16_t *slots, const int16_t *current)
{
    slots[*current] = command;
    W2D_CALL(w2d_l25_a_drawDialog)(1);
    W2D_CALL(w2d_l25_a_notifyView)();
}

static void open_city(int16_t page, const int16_t *city)
{
    W2D_CALL(w2d_l25_a_cityDialog)(page, city[CITY_X], city[CITY_Y]);
}

/* 2.2.4 b8b3:0207: runs a user-defined button's command (21-entry jump table at b8b3:0318), then notifies the
   view. city is game 0x17d/0x17f (segment 3ba8). */
void w2d_runUserButton(int16_t slot, const int16_t *slots, const int16_t *city)
{
    static const int16_t city_pages[5] = { 1, 0, 2, 3, 4 };
    const uint16_t command = (uint16_t)slots[slot];
    switch (command) {
    case 0: W2D_CALL(w2d_l25_a_moveAll)(); break;
    case 1: W2D_CALL(w2d_l25_a_disband)(); break;
    case 2: case 3: case 4: case 5: case 6:
        W2D_CALL(w2d_l25_a_command19)((int16_t)(command - 2));
        break;
    case 7: W2D_CALL(w2d_l25_a_quest)(); break;
    case 8: W2D_CALL(w2d_l25_a_heroDialog)(); break;
    case 9: W2D_CALL(w2d_l25_a_herolst)(); break;
    case 10: W2D_CALL(w2d_l25_a_search)(); break;
    case 11: case 12: case 13: case 14: case 15:
        open_city(city_pages[command - 11], city);
        break;
    case 16: W2D_CALL(w2d_l25_a_command36)(); break;
    case 17: case 18:
        W2D_CALL(w2d_l25_a_report)((int16_t)(command - 17));
        break;
    case 19: W2D_CALL(w2d_l25_a_rankings)(); break;
    case 20: W2D_CALL(w2d_l25_a_menuCommand)(42); break;
    default: break;
    }
    W2D_CALL(w2d_l25_a_notifyView)();
}

/* 2.2.4 b8b3:0342: makes another slot the edited one: repaints the old slot's frame, redraws the dialog. */
void w2d_selectUserButtonSlot(int16_t slot, const int16_t *rects, int16_t *current)
{
    if (*current == slot)
        return;
    const int16_t x = rects[2 * *current];
    const int16_t y = rects[2 * *current + 1];
    W2D_CALL(w2d_l25_a_paintRect)(x, y, (int16_t)(x + SLOT_WIDTH), (int16_t)(y + SLOT_HEIGHT));
    *current = slot;
    W2D_CALL(w2d_l25_a_drawDialog)(1);
    W2D_CALL(w2d_l25_a_notifyView)();
}
