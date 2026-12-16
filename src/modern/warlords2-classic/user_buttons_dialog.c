#include "user_buttons_dialog.h"
#include "lane7_calls.h"
#include <string.h>

/* shortcuts, from ds:0x3fa2: four menu commands, then their four places in UDB.DAT (-1 for none). */
enum { BUTTONS = 4, COMMANDS = 21, PLACES = 8, NO_COMMAND = 0 };
/* layout, from ds:0x49e: the empty button's picture, the commands' corners, the four buttons' corners and frames,
 * and the two headings. */
enum { EMPTY = 0, GRID = 0x30, SLOTS = 0x84, FRAMES = 0x94, HEADING = 0xb4, ADVICE = 0xb8 };
/* A record of UDB.DAT. */
enum { COMMAND = 0, NAME = 2, PICTURE = 0x34, RECORD_BYTES = 0x44 };
enum { SCREEN = 14, PICTURES = 0x2b, LOOK_NORMAL = 1, LOOK_GREY = 2, LOOK_OK = 0x126, LOOK_COMMAND = 0x127,
    LOOK_SLOT = 0x13c, LOOK_GAME = 0xb3, WRITE_ONLY = 1, READ_ONLY = 2 };
#define HEADING_TEXT 0x3125055cu
#define ADVICE_TEXT 0x3125056bu
#define CURRENT_FILE 0x31250596u /* UDB\UDB.CUR */
#define COMMAND_FILE 0x312505a2u /* UDB\UDB.DAT */

static void redraw(void)
{
    W2C_CALL(w2c_l7DrawButtons)(1);
    W2C_CALL(w2c_l7ButtonsLooks)();
}

void w2c_openUserButtonsDialog(uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(0);
    W2C_CALL(w2c_l4UseScreen)(SCREEN);
    W2C_CALL(w2c_l7DrawButtons)(0);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l7ButtonsLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_closeUserButtonsDialog(void)
{
    W2C_CALL(w2c_l7UdbSave)();
    W2C_CALL(w2c_l7UdbCompose)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}

void w2c_assignUserButtonCommand(int16_t place, const uint8_t *slot, uint8_t *shortcuts)
{
    l4_put(shortcuts, PLACES + 2 * l4_word(slot, 0), place);
    redraw();
}

void w2c_invokeUserButton(int16_t button, const uint8_t *shortcuts, const uint8_t *playing, const uint8_t *menu_locked)
{
    int16_t key = W2C_CALL(w2c_l7ShortcutKey)(l4_word(shortcuts, 2 * button));
    if (key > 0) W2C_CALL(w2c_l7PressKey)(key, 0);
    if (l4_word(playing, 0) && !l4_word(menu_locked, 0)) W2C_CALL(w2c_l7GameLooks)();
}

void w2c_updateUserButtonLooks(const uint8_t *shortcuts)
{
    for (int16_t i = 0; i < BUTTONS; ++i) {
        int16_t on = W2C_CALL(w2c_l7CommandOn)(l4_word(shortcuts, 2 * i));
        W2C_CALL(w2c_l4SetLook)(LOOK_GAME + i, on ? LOOK_NORMAL : LOOK_GREY);
    }
}

void w2c_selectUserButtonSlot(int16_t button, uint8_t *slot)
{
    l4_put(slot, 0, button);
    redraw();
}

void w2c_setUserButtonsDialogLooks(void)
{
    W2C_CALL(w2c_l4SetLook)(LOOK_OK, LOOK_NORMAL);
    for (int16_t i = 0; i < COMMANDS; ++i) W2C_CALL(w2c_l4SetLook)(LOOK_COMMAND + i, LOOK_NORMAL);
    for (int16_t i = 0; i < BUTTONS; ++i) W2C_CALL(w2c_l4SetLook)(LOOK_SLOT + i, LOOK_NORMAL);
}

static void draw_picture(const uint8_t *from, int16_t shift, int16_t width, const uint8_t *to)
{
    W2C_CALL(w2c_l4Part)(PICTURES, l4_word(from, 0) + shift, l4_word(from, 2), width, l4_word(from, 6),
        l4_word(to, 0), l4_word(to, 2));
}

/* The 21 commands: a picture is two halves, the right one for the command of the button being filled. */
static void draw_commands(int16_t again, int16_t filling, const uint8_t *layout, uint8_t *record)
{
    for (int16_t i = 0; i < COMMANDS; ++i) {
        const uint8_t *at = layout + GRID + 4 * i;
        W2C_CALL(w2c_l7CommandRecord)(i, record);
        int16_t half = l4_word(record, PICTURE + 4) / 2;
        draw_picture(record + PICTURE, filling == i ? half : 0, half, at);
        if (!again)
            W2C_CALL(w2c_l4TextAtOwn)(l4_word(at, 0) + 0x28, l4_word(at, 2) + 5, record + NAME);
    }
}

/* A button's picture, which also settles the command it stands for. */
static void draw_button(int16_t button, uint8_t *shortcuts, const uint8_t *layout, uint8_t *record)
{
    const uint8_t *from = layout + EMPTY;
    int16_t place = l4_word(shortcuts, PLACES + 2 * button), command = NO_COMMAND;
    if (place >= 0) {
        W2C_CALL(w2c_l7CommandRecord)(place, record);
        from = record + PICTURE;
        command = l4_word(record, COMMAND);
    }
    l4_put(shortcuts, 2 * button, command);
    draw_picture(from, 0, l4_word(from, 4) / 2, layout + SLOTS + 4 * button);
}

static void draw_frame(const uint8_t *frame)
{
    uint64_t area = l4_rect(l4_word(frame, 0), l4_word(frame, 2), l4_word(frame, 4), l4_word(frame, 6));
    W2C_CALL(w2c_l4Pen)(9);
    W2C_CALL(w2c_l4Frame)(&area);
}

void w2c_drawUserButtonsDialog(int16_t again, const uint8_t *slot, uint8_t *shortcuts, const uint8_t *layout, uint8_t *work)
{
    int16_t filling = l4_word(slot, 0);
    W2C_CALL(w2c_l4MouseHide)();
    if (!again) {
        W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(l4_word(layout, HEADING), l4_word(layout, HEADING + 2), HEADING_TEXT);
    }
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    draw_commands(again, l4_word(shortcuts, PLACES + 2 * filling), layout, work);
    if (!again) {
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(l4_word(layout, ADVICE), l4_word(layout, ADVICE + 2), ADVICE_TEXT);
    }
    for (int16_t i = 0; i < BUTTONS; ++i) {
        draw_button(i, shortcuts, layout, work);
        if (i == filling) draw_frame(layout + FRAMES + 8 * i);
    }
    memset(work, 0, RECORD_BYTES);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_getUserButtonHelpTitle(int16_t button, const uint8_t *shortcuts, uint8_t *title, uint8_t *work)
{
    W2C_CALL(w2c_l7CommandByName)(l4_word(shortcuts, 2 * button), work);
    strcpy((char *)title, (const char *)work + NAME);
    memset(work, 0, RECORD_BYTES);
}

void w2c_udbSave(const uint8_t *shortcuts)
{
    int16_t file = W2C_CALL(w2c_l7OpenForWrite)(CURRENT_FILE, WRITE_ONLY);
    if (file < 0) return;
    W2C_CALL(w2c_l4Write)(file, shortcuts, 2 * BUTTONS);
    W2C_CALL(w2c_l4Close)(file);
}

int16_t w2c_readUdbCommandName(int16_t index, uint8_t *record, uint8_t *work)
{
    int16_t file = W2C_CALL(w2c_l7OpenFile)(COMMAND_FILE, READ_ONLY);
    if (file < 0) return 0;
    W2C_CALL(w2c_l7ReadFile)(file, work, 2);
    int16_t count = l4_word(work, 0);
    l4_put(work, 0, 0);
    if (index >= count) return 0; /* and the file stays open */
    for (int16_t i = 0; i <= index; ++i) W2C_CALL(w2c_l7ReadFile)(file, record, RECORD_BYTES);
    W2C_CALL(w2c_l7CloseFile)(file);
    return 1;
}
